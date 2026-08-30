#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QKeySequence>
#include <QLabel>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPolygonF>
#include <QStatusBar>
#include <QSurfaceFormat>
#include <QTimer>
#include <QToolBar>
#include <QtMath>
#include <algorithm>

#include "canvas/canvas_commands.h"
#include "canvas/canvas_container.h"
#include "canvas/canvas_document.h"
#include "canvas/canvas_item.h"
#include "canvas/canvas_tools.h"
#include "canvas/canvas_view.h"

// ============================================================================
// 自定义绘制对象示例：五角星
// 继承 CanvasItem，实现 boundingRect() / draw(backend) / typeName()
// 即可接入整套架构（选择、移动、撤销/重做、删除，CPU/GPU 双后端渲染）
// ============================================================================
class StarItem : public CanvasItem
{
public:
    StarItem(const QPointF &center, qreal radius)
        : m_center(center)
        , m_radius(radius)
    {
    }

    QRectF boundingRect() const override
    {
        return QRectF(m_center.x() - m_radius, m_center.y() - m_radius,
                      2 * m_radius, 2 * m_radius)
            .adjusted(-2, -2, 2, 2);
    }

    void draw(RenderBackend &backend) const override
    {
        QPolygonF star;
        const int points = 10;
        for (int i = 0; i < points; ++i)
        {
            const qreal radius = (i % 2 == 0) ? m_radius : m_radius * 0.4;
            const qreal angle = qDegreesToRadians(90.0) + i * qDegreesToRadians(36.0);
            star << QPointF(m_center.x() + radius * std::cos(angle),
                            m_center.y() - radius * std::sin(angle));
        }

        RenderStyle s;
        s.penColor = QColor(255, 140, 0);
        s.penWidth = 2.0;
        s.brushColor = QColor(255, 200, 0, 120);
        s.selected = isSelected();
        backend.drawPolygon(star, s);
    }

    QString typeName() const override { return QStringLiteral("五角星"); }

    QRectF geometryRect() const override
    {
        return QRectF(m_center.x() - m_radius, m_center.y() - m_radius,
                      2 * m_radius, 2 * m_radius);
    }

    void setGeometryRect(const QRectF &rect) override
    {
        m_center = rect.center();
        m_radius = std::min(rect.width(), rect.height()) / 2.0;
    }

private:
    QPointF m_center;
    qreal m_radius;
};

int main(int argc, char *argv[])
{
    // raylib (GRAPHICS_API_OPENGL_33) 需要 OpenGL 3.3 上下文；
    // Qt5 QOpenGLWidget 默认创建 2.1，导致 rlglInit 崩溃。
    // 必须在 QApplication 创建前设置默认 surface format。
    QSurfaceFormat glFormat;
    glFormat.setVersion(3, 3);
    glFormat.setProfile(QSurfaceFormat::CoreProfile);
    glFormat.setDepthBufferSize(24);
    glFormat.setStencilBufferSize(8);
    glFormat.setSamples(4);          // 4x MSAA：GPU 后端的抗锯齿（网格/图形/文字边缘平滑）
    glFormat.setSwapInterval(1);   // 垂直同步：保证 frameSwapped 连续渲染与刷新率严格对齐
    QSurfaceFormat::setDefaultFormat(glFormat);

    QApplication app(argc, argv);

    auto *doc = new CanvasDocument;
    auto *container = new CanvasContainer(doc);

    // 诊断辅助：CANVAS_START_BACKEND=gpu 时窗口显示后延迟切换 GPU（模拟用户点击）
    if (qEnvironmentVariableIsSet("CANVAS_START_BACKEND") &&
        qgetenv("CANVAS_START_BACKEND") == "gpu")
    {
        QTimer::singleShot(800, container, [container] {
            qDebug("auto switching to GPU backend");
            container->setBackend(CanvasContainer::Backend::Gpu);
        });
    }

    QMainWindow win;
    win.setWindowTitle("Qt5 Canvas Demo — CPU/GPU 双后端渲染");
    win.setCentralWidget(container);
    win.resize(1200, 800);

    // ---- 工具栏：工具切换 ----
    auto *toolbar = win.addToolBar("工具");
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextOnly);

    auto *group = new QActionGroup(toolbar);
    group->setExclusive(true);

    auto addToolAction = [&](const QString &text, ToolType type)
    {
        auto *act = toolbar->addAction(text);
        act->setCheckable(true);
        act->setData(static_cast<int>(type));
        group->addAction(act);
        QObject::connect(act, &QAction::triggered, container,
                         [container, type] { container->setTool(type); });
        return act;
    };

    QAction *selectAct = addToolAction("选择", ToolType::Select);
    addToolAction("矩形", ToolType::DrawRectangle);
    addToolAction("椭圆", ToolType::DrawEllipse);
    addToolAction("直线", ToolType::DrawLine);
    selectAct->setChecked(true);

    // 工具被程序化切换时（如按 Esc）同步工具栏选中状态
    QObject::connect(container, &CanvasContainer::toolChanged, container,
                     [group](ToolType type) {
                         const auto acts = group->actions();
                         for (QAction *act : acts)
                             act->setChecked(act->data().toInt() ==
                                             static_cast<int>(type));
                     });

    toolbar->addSeparator();

    // ---- 渲染后端切换（运行时 CPU ↔ GPU）----
    auto *backendAct = toolbar->addAction("渲染后端: CPU");
    backendAct->setCheckable(true);
    backendAct->setToolTip("切换 CPU (QPainter) / GPU (raylib) 渲染后端");
    if (container->gpuAvailable())
    {
        QObject::connect(backendAct, &QAction::toggled, container,
                         [container, backendAct](bool gpu) {
                             container->setBackend(gpu ? CanvasContainer::Backend::Gpu
                                                       : CanvasContainer::Backend::Cpu);
                             backendAct->setText(gpu ? "渲染后端: GPU" : "渲染后端: CPU");
                         });
    }
    else
    {
        backendAct->setEnabled(false);
        backendAct->setText("渲染后端: CPU (GPU 不可用)");
    }

    toolbar->addSeparator();

    // ---- 撤销 / 重做 ----
    auto *undoAct = toolbar->addAction("撤销");
    auto *redoAct = toolbar->addAction("重做");
    QObject::connect(undoAct, &QAction::triggered, doc->undoStack(), &QUndoStack::undo);
    QObject::connect(redoAct, &QAction::triggered, doc->undoStack(), &QUndoStack::redo);
    QObject::connect(doc->undoStack(), &QUndoStack::canUndoChanged,
                     undoAct, &QAction::setEnabled);
    QObject::connect(doc->undoStack(), &QUndoStack::canRedoChanged,
                     redoAct, &QAction::setEnabled);
    undoAct->setEnabled(false);
    redoAct->setEnabled(false);

    toolbar->addSeparator();

    // ---- 添加自定义对象示例 ----
    auto *addStarAct = toolbar->addAction("添加五角星");
    QObject::connect(addStarAct, &QAction::triggered, doc, [doc] {
        static int count = 0;
        const qreal radius = 40 + (count % 3) * 25;
        const QPointF center(150 + (count % 6) * 120, 120 + (count / 6 % 5) * 110);
        ++count;
        doc->undoStack()->push(new AddItemCommand(doc, new StarItem(center, radius)));
    });

    // ---- 菜单 ----
    QMenu *fileMenu = win.menuBar()->addMenu("文件");
    fileMenu->addAction("退出", &win, &QMainWindow::close, QKeySequence::Quit);

    QMenu *editMenu = win.menuBar()->addMenu("编辑");
    editMenu->addAction(undoAct);
    editMenu->addAction(redoAct);
    editMenu->addSeparator();
    QAction *clearAct = editMenu->addAction("清空画布");
    QObject::connect(clearAct, &QAction::triggered, doc, [doc] {
        const auto items = doc->items();
        if (items.isEmpty())
            return;
        auto *cmd = new QUndoCommand(QObject::tr("清空画布"));
        for (CanvasItem *it : items)
            new RemoveItemCommand(doc, it, cmd);
        doc->undoStack()->push(cmd);
    });

    QMenu *viewMenu = win.menuBar()->addMenu("视图");
    QAction *zoomInAct = viewMenu->addAction("放大");
    QAction *zoomOutAct = viewMenu->addAction("缩小");
    QAction *fitAct = viewMenu->addAction("重置视图");
    QObject::connect(zoomInAct, &QAction::triggered, container,
                     [container] { container->view()->zoomBy(1.25); });
    QObject::connect(zoomOutAct, &QAction::triggered, container,
                     [container] { container->view()->zoomBy(0.8); });
    QObject::connect(fitAct, &QAction::triggered, container, [container] {
        container->setViewState(1.0, QPointF());
    });

    QMenu *renderMenu = win.menuBar()->addMenu("渲染");
    renderMenu->addAction(backendAct);

    // ---- 状态栏 ----
    auto *statusLabel = new QLabel;
    win.statusBar()->addWidget(statusLabel);

    // 右侧固定坐标显示
    auto *coordLabel = new QLabel("x: 0.00  y: 0.00");
    coordLabel->setMinimumWidth(150);
    coordLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    win.statusBar()->addPermanentWidget(coordLabel);

    auto toolName = [](ToolType type) {
        switch (type)
        {
        case ToolType::Select:        return QStringLiteral("选择");
        case ToolType::DrawRectangle: return QStringLiteral("矩形");
        case ToolType::DrawEllipse:   return QStringLiteral("椭圆");
        case ToolType::DrawLine:      return QStringLiteral("直线");
        }
        return QStringLiteral("?");
    };
    auto updateStatus = [statusLabel, toolName, container]() {
        const QString backend = container->backend() == CanvasContainer::Backend::Gpu
                                    ? "GPU (raylib)"
                                    : "CPU (QPainter)";
        statusLabel->setText(
            QString("工具: %1  |  后端: %2  |  中键拖拽平移  Ctrl+滚轮缩放  "
                    "Ctrl+Z 撤销  Ctrl+Shift+Z 重做  Delete 删除")
                .arg(toolName(container->toolType()), backend));
    };
    QObject::connect(container, &CanvasContainer::toolChanged, container, updateStatus);
    QObject::connect(container, &CanvasContainer::backendChanged, container, updateStatus);
    updateStatus();

    // 鼠标场景坐标 → 状态栏
    QObject::connect(container, &CanvasContainer::mouseScenePosChanged,
                     coordLabel, [coordLabel](const QPointF &p) {
                         coordLabel->setText(QStringLiteral("x: %1  y: %2")
                                                 .arg(p.x(), 0, 'f', 2)
                                                 .arg(p.y(), 0, 'f', 2));
                     });
    QObject::connect(container, &CanvasContainer::mouseLeftCanvas,
                     coordLabel, [coordLabel] {
                         coordLabel->setText(QStringLiteral("x: --  y: --"));
                     });

    win.show();
    return app.exec();
}
