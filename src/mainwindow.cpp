#include "mainwindow.h"
#include "canvas.h"
#include "layermanager.h"
#include "widgets/layerwidget.h"
#include "colorpicker.h"
#include "widgets/tooloptionswidget.h"
#include "commandhistory.h"
#include "dialogs/newdocumentdialog.h"
#include "dialogs/preferencesdialog.h"
#include "dialogs/aboutdialog.h"
#include "filters/blurfilter.h"
#include "filters/sharpenfilter.h"
#include "filters/coloradjustfilter.h"
#include "tools/brushtool.h"
#include "tools/pentool.h"
#include "tools/penciltool.h"
#include "tools/erasertool.h"
#include "tools/linetool.h"
#include "tools/rectangletool.h"
#include "tools/ellipsetool.h"
#include "tools/polygontool.h"
#include "tools/selecttool.h"
#include "tools/texttool.h"
#include "tools/filltool.h"
#include "tools/spraytool.h"
#include "tools/calligraphytool.h"
#include "thememanager.h"
#include <QApplication>
#include <QSettings>
#include <QFileDialog>
#include <QMessageBox>
#include <QCloseEvent>
#include <QLabel>
#include <QTimer>
#include <QFileInfo>
#include <QClipboard>
#include <QGuiApplication>
#include <QInputDialog>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPrinter>
#include <QPrintDialog>

static QIcon makeActionIcon(const QString &kind)
{
    QPixmap pixmap(28, 28);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QColor ink(245, 247, 250);
    const QColor accent(87, 193, 255);
    QPen pen(ink, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);

    if (kind == "new") {
        painter.drawRect(6, 6, 16, 16);
        painter.drawLine(14, 9, 14, 19);
        painter.drawLine(9, 14, 19, 14);
    } else if (kind == "open") {
        painter.drawRoundedRect(4, 11, 20, 10, 3, 3);
        painter.drawLine(8, 11, 11, 7);
        painter.drawLine(11, 7, 18, 7);
    } else if (kind == "save") {
        painter.drawRoundedRect(6, 5, 16, 18, 2, 2);
        painter.drawLine(9, 8, 19, 8);
        painter.drawRect(10, 14, 8, 6);
    } else if (kind == "print") {
        painter.drawRect(7, 5, 14, 6);
        painter.drawRoundedRect(6, 11, 16, 8, 2, 2);
        painter.drawRect(8, 17, 12, 6);
    } else if (kind == "undo") {
        painter.drawArc(5, 7, 14, 14, 40 * 16, 220 * 16);
        painter.drawLine(7, 11, 4, 8);
        painter.drawLine(7, 11, 7, 6);
    } else if (kind == "redo") {
        painter.drawArc(9, 7, 14, 14, -80 * 16, 220 * 16);
        painter.drawLine(21, 11, 24, 8);
        painter.drawLine(21, 11, 21, 6);
    } else if (kind == "cut") {
        painter.drawEllipse(6, 16, 5, 5);
        painter.drawEllipse(17, 16, 5, 5);
        painter.drawLine(9, 18, 19, 7);
        painter.drawLine(9, 7, 19, 18);
    } else if (kind == "copy") {
        painter.drawRect(8, 8, 10, 12);
        painter.drawRect(11, 5, 10, 12);
    } else if (kind == "paste") {
        painter.drawRoundedRect(8, 7, 12, 16, 2, 2);
        painter.drawRoundedRect(10, 4, 8, 5, 2, 2);
        painter.drawLine(12, 12, 18, 12);
        painter.drawLine(12, 16, 18, 16);
    } else if (kind == "zoom-in" || kind == "zoom-out") {
        painter.drawEllipse(5, 5, 13, 13);
        painter.drawLine(16, 16, 22, 22);
        painter.drawLine(8, 11, 15, 11);
        if (kind == "zoom-in") {
            painter.drawLine(11, 8, 11, 15);
        }
    } else if (kind == "brush") {
        painter.drawLine(8, 20, 20, 8);
        painter.drawLine(19, 7, 22, 10);
    } else if (kind == "pen") {
        painter.drawLine(8, 20, 20, 8);
        painter.drawLine(17, 7, 21, 11);
        painter.drawPoint(7, 21);
    } else if (kind == "pencil") {
        painter.drawLine(8, 20, 20, 8);
        painter.drawLine(7, 21, 10, 18);
        painter.drawLine(18, 10, 21, 7);
    } else if (kind == "eraser") {
        painter.drawRoundedRect(8, 10, 12, 8, 2, 2);
        painter.drawLine(9, 18, 19, 18);
    } else if (kind == "line") {
        painter.drawLine(6, 20, 22, 8);
    } else if (kind == "rectangle") {
        painter.drawRect(6, 8, 16, 12);
    } else if (kind == "ellipse") {
        painter.drawEllipse(6, 8, 16, 12);
    } else if (kind == "polygon") {
        QPolygon polygon;
        polygon << QPoint(7, 18) << QPoint(13, 7) << QPoint(21, 11) << QPoint(18, 20);
        painter.drawPolygon(polygon);
    } else if (kind == "select") {
        QPainterPath path;
        path.moveTo(7, 5);
        path.lineTo(20, 13);
        path.lineTo(14, 15);
        path.lineTo(17, 22);
        path.lineTo(14, 23);
        path.lineTo(11, 16);
        path.lineTo(7, 20);
        path.closeSubpath();
        painter.fillPath(path, ink);
    } else if (kind == "text") {
        QFont font("Segoe UI", 15, QFont::Bold);
        painter.setFont(font);
        painter.setPen(accent);
        painter.drawText(pixmap.rect(), Qt::AlignCenter, "T");
    } else if (kind == "fill") {
        painter.drawLine(8, 9, 16, 17);
        painter.drawLine(16, 17, 20, 13);
        painter.setBrush(accent);
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(11, 18, 7, 7);
    } else if (kind == "spray") {
        painter.drawLine(9, 18, 14, 10);
        painter.drawPoint(17, 9);
        painter.drawPoint(20, 12);
        painter.drawPoint(22, 8);
        painter.drawPoint(18, 15);
    } else if (kind == "calligraphy") {
        painter.drawLine(9, 20, 17, 8);
        painter.drawLine(17, 8, 21, 12);
        painter.drawLine(7, 18, 13, 22);
    } else if (kind == "layer-new") {
        painter.drawRect(6, 9, 12, 10);
        painter.drawRect(10, 5, 12, 10);
        painter.drawLine(20, 18, 20, 24);
        painter.drawLine(17, 21, 23, 21);
    } else if (kind == "layer-delete") {
        painter.drawRect(8, 8, 12, 14);
        painter.drawLine(10, 10, 18, 18);
        painter.drawLine(18, 10, 10, 18);
    }

    return QIcon(pixmap);
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_canvas(nullptr)
    , m_commandHistory(nullptr)
    , m_isModified(false)
{
    setWindowTitle("Drawing App");
    resize(1400, 900);
    
    m_canvas = new Canvas(this);
    setCentralWidget(m_canvas);
    
    m_commandHistory = new CommandHistory(this);
    m_canvas->setCommandHistory(m_commandHistory);
    
    createActions();
    createMenus();
    createToolBars();
    createDockWidgets();
    createStatusBar();
    setupConnections();

    loadSettings();
    
    m_brushAction->setChecked(true);
    selectTool();
    
    updateTitle();
    updateUndoRedoActions();
}

MainWindow::~MainWindow()
{
    saveSettings();
}

void MainWindow::createActions()
{
    // File actions
    m_newAction = new QAction(makeActionIcon("new"), tr("&New"), this);
    m_newAction->setShortcut(QKeySequence::New);
    connect(m_newAction, &QAction::triggered, this, &MainWindow::newDocument);
    
    m_openAction = new QAction(makeActionIcon("open"), tr("&Open..."), this);
    m_openAction->setShortcut(QKeySequence::Open);
    connect(m_openAction, &QAction::triggered, this, &MainWindow::openDocument);
    
    m_saveAction = new QAction(makeActionIcon("save"), tr("&Save"), this);
    m_saveAction->setShortcut(QKeySequence::Save);
    connect(m_saveAction, &QAction::triggered, this, &MainWindow::saveDocument);
    
    m_saveAsAction = new QAction(tr("Save &As..."), this);
    m_saveAsAction->setShortcut(QKeySequence::SaveAs);
    connect(m_saveAsAction, &QAction::triggered, this, &MainWindow::saveDocumentAs);
    
    m_exportAction = new QAction(tr("&Export Image..."), this);
    connect(m_exportAction, &QAction::triggered, this, &MainWindow::exportImage);
    
    m_printAction = new QAction(makeActionIcon("print"), tr("&Print..."), this);
    m_printAction->setShortcut(QKeySequence::Print);
    connect(m_printAction, &QAction::triggered, this, &MainWindow::print);
    
    m_exitAction = new QAction(tr("E&xit"), this);
    m_exitAction->setShortcut(QKeySequence::Quit);
    connect(m_exitAction, &QAction::triggered, this, &QWidget::close);
    
    // Edit actions
    m_undoAction = new QAction(makeActionIcon("undo"), tr("&Undo"), this);
    m_undoAction->setShortcut(QKeySequence::Undo);
    connect(m_undoAction, &QAction::triggered, this, &MainWindow::undo);
    
    m_redoAction = new QAction(makeActionIcon("redo"), tr("&Redo"), this);
    m_redoAction->setShortcut(QKeySequence::Redo);
    connect(m_redoAction, &QAction::triggered, this, &MainWindow::redo);
    
    m_cutAction = new QAction(makeActionIcon("cut"), tr("Cu&t"), this);
    m_cutAction->setShortcut(QKeySequence::Cut);
    connect(m_cutAction, &QAction::triggered, this, &MainWindow::cut);
    
    m_copyAction = new QAction(makeActionIcon("copy"), tr("&Copy"), this);
    m_copyAction->setShortcut(QKeySequence::Copy);
    connect(m_copyAction, &QAction::triggered, this, &MainWindow::copy);
    
    m_pasteAction = new QAction(makeActionIcon("paste"), tr("&Paste"), this);
    m_pasteAction->setShortcut(QKeySequence::Paste);
    connect(m_pasteAction, &QAction::triggered, this, &MainWindow::paste);
    
    m_selectAllAction = new QAction(tr("Select &All"), this);
    m_selectAllAction->setShortcut(QKeySequence::SelectAll);
    connect(m_selectAllAction, &QAction::triggered, this, &MainWindow::selectAll);
    
    m_deselectAction = new QAction(tr("&Deselect"), this);
    m_deselectAction->setShortcut(Qt::CTRL | Qt::Key_D);
    connect(m_deselectAction, &QAction::triggered, this, &MainWindow::deselectAll);
    
    // View actions
    m_zoomInAction = new QAction(makeActionIcon("zoom-in"), tr("Zoom &In"), this);
    m_zoomInAction->setShortcut(QKeySequence::ZoomIn);
    connect(m_zoomInAction, &QAction::triggered, this, &MainWindow::zoomIn);
    
    m_zoomOutAction = new QAction(makeActionIcon("zoom-out"), tr("Zoom &Out"), this);
    m_zoomOutAction->setShortcut(QKeySequence::ZoomOut);
    connect(m_zoomOutAction, &QAction::triggered, this, &MainWindow::zoomOut);
    
    m_zoomFitAction = new QAction(tr("Zoom to &Fit"), this);
    m_zoomFitAction->setShortcut(Qt::CTRL | Qt::Key_0);
    connect(m_zoomFitAction, &QAction::triggered, this, &MainWindow::zoomFit);
    
    m_zoomActualAction = new QAction(tr("&Actual Size"), this);
    m_zoomActualAction->setShortcut(Qt::CTRL | Qt::Key_1);
    connect(m_zoomActualAction, &QAction::triggered, this, &MainWindow::zoomActual);
    
    m_gridAction = new QAction(tr("Show &Grid"), this);
    m_gridAction->setCheckable(true);
    connect(m_gridAction, &QAction::triggered, this, &MainWindow::toggleGrid);
    
    m_rulersAction = new QAction(tr("Show &Rulers"), this);
    m_rulersAction->setCheckable(true);
    connect(m_rulersAction, &QAction::triggered, this, &MainWindow::toggleRulers);

    // Image actions
    m_resizeAction = new QAction(tr("&Resize Canvas..."), this);
    connect(m_resizeAction, &QAction::triggered, this, &MainWindow::resizeCanvas);

    m_cropAction = new QAction(tr("&Crop to Content"), this);
    connect(m_cropAction, &QAction::triggered, this, &MainWindow::cropCanvas);

    m_rotateAction = new QAction(tr("Rotate 90 Degrees &Clockwise"), this);
    connect(m_rotateAction, &QAction::triggered, this, &MainWindow::rotateImage);

    m_flipHAction = new QAction(tr("Flip &Horizontal"), this);
    connect(m_flipHAction, &QAction::triggered, this, &MainWindow::flipHorizontal);

    m_flipVAction = new QAction(tr("Flip &Vertical"), this);
    connect(m_flipVAction, &QAction::triggered, this, &MainWindow::flipVertical);
    
    // Tool actions
    m_toolActionGroup = new QActionGroup(this);
    
    m_brushAction = new QAction(makeActionIcon("brush"), tr("&Brush"), this);
    m_brushAction->setCheckable(true);
    m_brushAction->setShortcut(Qt::Key_B);
    m_toolActionGroup->addAction(m_brushAction);
    
    m_penAction = new QAction(makeActionIcon("pen"), tr("&Pen"), this);
    m_penAction->setCheckable(true);
    m_penAction->setShortcut(Qt::Key_P);
    m_toolActionGroup->addAction(m_penAction);
    
    m_pencilAction = new QAction(makeActionIcon("pencil"), tr("Pe&ncil"), this);
    m_pencilAction->setCheckable(true);
    m_pencilAction->setShortcut(Qt::Key_N);
    m_toolActionGroup->addAction(m_pencilAction);
    
    m_eraserAction = new QAction(makeActionIcon("eraser"), tr("&Eraser"), this);
    m_eraserAction->setCheckable(true);
    m_eraserAction->setShortcut(Qt::Key_E);
    m_toolActionGroup->addAction(m_eraserAction);
    
    m_lineAction = new QAction(makeActionIcon("line"), tr("&Line"), this);
    m_lineAction->setCheckable(true);
    m_lineAction->setShortcut(Qt::Key_L);
    m_toolActionGroup->addAction(m_lineAction);
    
    m_rectAction = new QAction(makeActionIcon("rectangle"), tr("&Rectangle"), this);
    m_rectAction->setCheckable(true);
    m_rectAction->setShortcut(Qt::Key_R);
    m_toolActionGroup->addAction(m_rectAction);
    
    m_ellipseAction = new QAction(makeActionIcon("ellipse"), tr("Elli&pse"), this);
    m_ellipseAction->setCheckable(true);
    m_ellipseAction->setShortcut(Qt::Key_O);
    m_toolActionGroup->addAction(m_ellipseAction);
    
    m_polygonAction = new QAction(makeActionIcon("polygon"), tr("Pol&ygon"), this);
    m_polygonAction->setCheckable(true);
    m_polygonAction->setShortcut(Qt::Key_Y);
    m_toolActionGroup->addAction(m_polygonAction);
    
    m_selectAction = new QAction(makeActionIcon("select"), tr("&Select"), this);
    m_selectAction->setCheckable(true);
    m_selectAction->setShortcut(Qt::Key_S);
    m_toolActionGroup->addAction(m_selectAction);
    
    m_textAction = new QAction(makeActionIcon("text"), tr("&Text"), this);
    m_textAction->setCheckable(true);
    m_textAction->setShortcut(Qt::Key_T);
    m_toolActionGroup->addAction(m_textAction);
    
    m_fillAction = new QAction(makeActionIcon("fill"), tr("&Fill"), this);
    m_fillAction->setCheckable(true);
    m_fillAction->setShortcut(Qt::Key_F);
    m_toolActionGroup->addAction(m_fillAction);
    
    m_sprayAction = new QAction(makeActionIcon("spray"), tr("S&pray"), this);
    m_sprayAction->setCheckable(true);
    m_sprayAction->setShortcut(Qt::Key_A);
    m_toolActionGroup->addAction(m_sprayAction);
    
    m_calligraphyAction = new QAction(makeActionIcon("calligraphy"), tr("&Calligraphy"), this);
    m_calligraphyAction->setCheckable(true);
    m_calligraphyAction->setShortcut(Qt::Key_C);
    m_toolActionGroup->addAction(m_calligraphyAction);
    
    connect(m_toolActionGroup, &QActionGroup::triggered, this, &MainWindow::selectTool);
    
    // Layer actions
    m_newLayerAction = new QAction(makeActionIcon("layer-new"), tr("&New Layer"), this);
    m_newLayerAction->setShortcut(Qt::CTRL | Qt::SHIFT | Qt::Key_N);
    connect(m_newLayerAction, &QAction::triggered, this, &MainWindow::newLayer);
    
    m_duplicateLayerAction = new QAction(tr("&Duplicate Layer"), this);
    connect(m_duplicateLayerAction, &QAction::triggered, this, &MainWindow::duplicateLayer);
    
    m_deleteLayerAction = new QAction(makeActionIcon("layer-delete"), tr("D&elete Layer"), this);
    connect(m_deleteLayerAction, &QAction::triggered, this, &MainWindow::deleteLayer);
    
    m_mergeDownAction = new QAction(tr("&Merge Down"), this);
    m_mergeDownAction->setShortcut(Qt::CTRL | Qt::Key_E);
    connect(m_mergeDownAction, &QAction::triggered, this, &MainWindow::mergeDown);
    
    m_flattenAction = new QAction(tr("&Flatten Image"), this);
    connect(m_flattenAction, &QAction::triggered, this, &MainWindow::flattenImage);

    // Filter actions
    m_blurAction = new QAction(tr("&Blur..."), this);
    connect(m_blurAction, &QAction::triggered, this, &MainWindow::applyBlur);

    m_sharpenAction = new QAction(tr("&Sharpen..."), this);
    connect(m_sharpenAction, &QAction::triggered, this, &MainWindow::applySharpen);

    m_brightnessAction = new QAction(tr("Adjust &Brightness..."), this);
    connect(m_brightnessAction, &QAction::triggered, this, &MainWindow::adjustBrightness);

    m_contrastAction = new QAction(tr("Adjust &Contrast..."), this);
    connect(m_contrastAction, &QAction::triggered, this, &MainWindow::adjustContrast);

    m_hueSatAction = new QAction(tr("&Hue / Saturation..."), this);
    connect(m_hueSatAction, &QAction::triggered, this, &MainWindow::adjustHueSaturation);
    
    // Preferences and Help
    m_preferencesAction = new QAction(tr("&Preferences..."), this);
    connect(m_preferencesAction, &QAction::triggered, this, &MainWindow::showPreferences);

    // Theme actions
    m_darkThemeAction = new QAction(tr("&Dark Theme"), this);
    m_darkThemeAction->setCheckable(true);
    m_darkThemeAction->setChecked(true);
    connect(m_darkThemeAction, &QAction::triggered, this, [this]() {
        ThemeManager::instance()->setTheme(ThemeManager::DarkTheme);
        m_darkThemeAction->setChecked(true);
        m_lightThemeAction->setChecked(false);
        m_systemThemeAction->setChecked(false);
    });

    m_lightThemeAction = new QAction(tr("&Light Theme"), this);
    m_lightThemeAction->setCheckable(true);
    connect(m_lightThemeAction, &QAction::triggered, this, [this]() {
        ThemeManager::instance()->setTheme(ThemeManager::LightTheme);
        m_darkThemeAction->setChecked(false);
        m_lightThemeAction->setChecked(true);
        m_systemThemeAction->setChecked(false);
    });

    m_systemThemeAction = new QAction(tr("&System Theme"), this);
    m_systemThemeAction->setCheckable(true);
    connect(m_systemThemeAction, &QAction::triggered, this, [this]() {
        ThemeManager::instance()->setTheme(ThemeManager::SystemTheme);
        m_darkThemeAction->setChecked(false);
        m_lightThemeAction->setChecked(false);
        m_systemThemeAction->setChecked(true);
    });
    
    m_aboutAction = new QAction(tr("&About"), this);
    connect(m_aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
    
    m_helpAction = new QAction(tr("&Help"), this);
    m_helpAction->setShortcut(QKeySequence::HelpContents);
    connect(m_helpAction, &QAction::triggered, this, &MainWindow::showHelp);
}

void MainWindow::createMenus()
{
    QMenuBar *menuBar = this->menuBar();
    
    // File menu
    QMenu *fileMenu = menuBar->addMenu(tr("&File"));
    fileMenu->addAction(m_newAction);
    fileMenu->addAction(m_openAction);
    fileMenu->addSeparator();
    fileMenu->addAction(m_saveAction);
    fileMenu->addAction(m_saveAsAction);
    fileMenu->addAction(m_exportAction);
    fileMenu->addSeparator();
    fileMenu->addAction(m_printAction);
    fileMenu->addSeparator();
    fileMenu->addAction(m_exitAction);
    
    // Edit menu
    QMenu *editMenu = menuBar->addMenu(tr("&Edit"));
    editMenu->addAction(m_undoAction);
    editMenu->addAction(m_redoAction);
    editMenu->addSeparator();
    editMenu->addAction(m_cutAction);
    editMenu->addAction(m_copyAction);
    editMenu->addAction(m_pasteAction);
    editMenu->addSeparator();
    editMenu->addAction(m_selectAllAction);
    editMenu->addAction(m_deselectAction);
    
    // View menu
    QMenu *viewMenu = menuBar->addMenu(tr("&View"));
    viewMenu->addAction(m_zoomInAction);
    viewMenu->addAction(m_zoomOutAction);
    viewMenu->addAction(m_zoomFitAction);
    viewMenu->addAction(m_zoomActualAction);
    viewMenu->addSeparator();
    viewMenu->addAction(m_gridAction);
    viewMenu->addAction(m_rulersAction);
    
    // Layer menu
    QMenu *layerMenu = menuBar->addMenu(tr("&Layer"));
    layerMenu->addAction(m_newLayerAction);
    layerMenu->addAction(m_duplicateLayerAction);
    layerMenu->addAction(m_deleteLayerAction);
    layerMenu->addSeparator();
    layerMenu->addAction(m_mergeDownAction);
    layerMenu->addAction(m_flattenAction);

    // Image menu
    QMenu *imageMenu = menuBar->addMenu(tr("&Image"));
    imageMenu->addAction(m_resizeAction);
    imageMenu->addAction(m_cropAction);
    imageMenu->addSeparator();
    imageMenu->addAction(m_rotateAction);
    imageMenu->addAction(m_flipHAction);
    imageMenu->addAction(m_flipVAction);

    // Filters menu
    QMenu *filtersMenu = menuBar->addMenu(tr("F&ilters"));
    filtersMenu->addAction(m_blurAction);
    filtersMenu->addAction(m_sharpenAction);
    filtersMenu->addSeparator();
    filtersMenu->addAction(m_brightnessAction);
    filtersMenu->addAction(m_contrastAction);
    filtersMenu->addAction(m_hueSatAction);
    
    // Tools menu
    QMenu *toolsMenu = menuBar->addMenu(tr("&Tools"));
    toolsMenu->addAction(m_brushAction);
    toolsMenu->addAction(m_penAction);
    toolsMenu->addAction(m_pencilAction);
    toolsMenu->addAction(m_eraserAction);
    toolsMenu->addSeparator();
    toolsMenu->addAction(m_lineAction);
    toolsMenu->addAction(m_rectAction);
    toolsMenu->addAction(m_ellipseAction);
    toolsMenu->addAction(m_polygonAction);
    toolsMenu->addSeparator();
    toolsMenu->addAction(m_selectAction);
    toolsMenu->addAction(m_textAction);
    toolsMenu->addAction(m_fillAction);
    toolsMenu->addSeparator();
    toolsMenu->addAction(m_sprayAction);
    toolsMenu->addAction(m_calligraphyAction);
    toolsMenu->addSeparator();

    // Theme submenu
    QMenu *themeMenu = toolsMenu->addMenu(tr("&Theme"));
    themeMenu->addAction(m_darkThemeAction);
    themeMenu->addAction(m_lightThemeAction);
    themeMenu->addAction(m_systemThemeAction);

    toolsMenu->addSeparator();
    toolsMenu->addAction(m_preferencesAction);
    
    // Help menu
    QMenu *helpMenu = menuBar->addMenu(tr("&Help"));
    helpMenu->addAction(m_helpAction);
    helpMenu->addSeparator();
    helpMenu->addAction(m_aboutAction);
}

void MainWindow::createToolBars()
{
    // File toolbar
    m_fileToolBar = addToolBar(tr("File"));
    m_fileToolBar->setObjectName("FileToolBar");
    m_fileToolBar->addAction(m_newAction);
    m_fileToolBar->addAction(m_openAction);
    m_fileToolBar->addAction(m_saveAction);
    
    // Edit toolbar
    m_editToolBar = addToolBar(tr("Edit"));
    m_editToolBar->setObjectName("EditToolBar");
    m_editToolBar->addAction(m_undoAction);
    m_editToolBar->addAction(m_redoAction);
    
    // Tools toolbar
    m_toolsToolBar = addToolBar(tr("Tools"));
    m_toolsToolBar->setObjectName("ToolsToolBar");
    m_toolsToolBar->addAction(m_brushAction);
    m_toolsToolBar->addAction(m_penAction);
    m_toolsToolBar->addAction(m_pencilAction);
    m_toolsToolBar->addAction(m_eraserAction);
    m_toolsToolBar->addSeparator();
    m_toolsToolBar->addAction(m_lineAction);
    m_toolsToolBar->addAction(m_rectAction);
    m_toolsToolBar->addAction(m_ellipseAction);
    m_toolsToolBar->addAction(m_polygonAction);
    m_toolsToolBar->addSeparator();
    m_toolsToolBar->addAction(m_selectAction);
    m_toolsToolBar->addAction(m_textAction);
    m_toolsToolBar->addAction(m_fillAction);
    m_toolsToolBar->addSeparator();
    m_toolsToolBar->addAction(m_sprayAction);
    m_toolsToolBar->addAction(m_calligraphyAction);
    
    // View toolbar
    m_viewToolBar = addToolBar(tr("View"));
    m_viewToolBar->setObjectName("ViewToolBar");
    m_viewToolBar->addAction(m_zoomInAction);
    m_viewToolBar->addAction(m_zoomOutAction);
}

void MainWindow::createDockWidgets()
{
    // Layer dock widget
    m_layerDock = new QDockWidget(tr("Layers"), this);
    m_layerDock->setObjectName("LayerDock");
    m_layerWidget = new LayerWidget(m_canvas->getLayerManager(), this);
    m_layerDock->setWidget(m_layerWidget);
    addDockWidget(Qt::RightDockWidgetArea, m_layerDock);
    
    // Color picker dock widget
    m_colorDock = new QDockWidget(tr("Colors"), this);
    m_colorDock->setObjectName("ColorDock");
    m_colorPicker = new ColorPicker(this);
    m_colorDock->setWidget(m_colorPicker);
    addDockWidget(Qt::RightDockWidgetArea, m_colorDock);
    
    // Tool options dock widget
    m_toolOptionsDock = new QDockWidget(tr("Tool Options"), this);
    m_toolOptionsDock->setObjectName("ToolOptionsDock");
    m_toolOptionsWidget = new ToolOptionsWidget(this);
    m_toolOptionsWidget->setCanvas(m_canvas);
    m_toolOptionsDock->setWidget(m_toolOptionsWidget);
    addDockWidget(Qt::LeftDockWidgetArea, m_toolOptionsDock);
}

void MainWindow::createStatusBar()
{
    statusBar()->showMessage(tr("Ready"));
}

void MainWindow::setupConnections()
{
    connect(m_canvas, &Canvas::modified, this, [this]() {
        m_isModified = true;
        updateTitle();
    });
    
    connect(m_commandHistory, &CommandHistory::canUndoChanged, this, &MainWindow::updateUndoRedoActions);
    connect(m_commandHistory, &CommandHistory::canRedoChanged, this, &MainWindow::updateUndoRedoActions);
    connect(m_commandHistory, &CommandHistory::commandExecuted, m_canvas, 
            static_cast<void (QWidget::*)()>(&QWidget::update));
    
    connect(m_colorPicker, &ColorPicker::colorChanged, m_canvas, &Canvas::setPrimaryColor);
    connect(m_canvas, &Canvas::cursorPositionChanged, this, &MainWindow::updateStatusBar);
    connect(m_canvas, &Canvas::zoomChanged, this, [this](qreal zoom) {
        statusBar()->showMessage(tr("Zoom: %1%").arg(zoom * 100, 0, 'f', 0), 2000);
    });
    
    connect(m_canvas->getLayerManager(), &LayerManager::layersChanged, m_canvas, 
            static_cast<void (QWidget::*)()>(&QWidget::update));
    connect(m_canvas->getLayerManager(), &LayerManager::currentLayerChanged, m_canvas,
            static_cast<void (QWidget::*)()>(&QWidget::update));
}

void MainWindow::newDocument()
{
    NewDocumentDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        m_canvas->newDocument(dialog.width(), dialog.height(), dialog.backgroundColor());
        m_currentFilePath.clear();
        m_isModified = false;
        updateTitle();
    }
}

void MainWindow::openDocument()
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Open Document"),
        QString(), tr("Images (*.png *.jpg *.bmp);;All Files (*)"));
    
    if (!fileName.isEmpty()) {
        if (m_canvas->loadDocument(fileName)) {
            m_currentFilePath = fileName;
            m_isModified = false;
            updateTitle();
        }
    }
}

void MainWindow::saveDocument()
{
    if (m_currentFilePath.isEmpty()) {
        saveDocumentAs();
    } else {
        if (m_canvas->saveDocument(m_currentFilePath)) {
            m_isModified = false;
            updateTitle();
        }
    }
}

void MainWindow::saveDocumentAs()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("Save Document"),
        QString(), tr("PNG Image (*.png);;JPEG Image (*.jpg);;BMP Image (*.bmp)"));
    
    if (!fileName.isEmpty()) {
        if (m_canvas->saveDocument(fileName)) {
            m_currentFilePath = fileName;
            m_isModified = false;
            updateTitle();
        }
    }
}

void MainWindow::exportImage() { saveDocumentAs(); }

void MainWindow::print()
{
    QPrinter printer(QPrinter::HighResolution);
    QPrintDialog dialog(&printer, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    QImage image = m_canvas->getCompositeImage();
    if (image.isNull()) {
        return;
    }

    QPainter painter(&printer);
    QRect targetRect = painter.viewport();
    QSize scaledSize = image.size();
    scaledSize.scale(targetRect.size(), Qt::KeepAspectRatio);
    painter.setViewport(targetRect.x(), targetRect.y(), scaledSize.width(), scaledSize.height());
    painter.setWindow(image.rect());
    painter.drawImage(0, 0, image);
}

// Edit menu 
void MainWindow::undo() { m_commandHistory->undo(); }
void MainWindow::redo() { m_commandHistory->redo(); }
void MainWindow::cut()
{
    copy();
    if (!m_canvas->clearCurrentLayer()) {
        statusBar()->showMessage(tr("Nothing to cut from the current layer"), 2000);
    }
}

void MainWindow::copy()
{
    const QImage image = m_canvas->getCompositeImage();
    if (!image.isNull()) {
        QGuiApplication::clipboard()->setImage(image);
        statusBar()->showMessage(tr("Copied image to clipboard"), 2000);
    }
}

void MainWindow::paste()
{
    const QImage image = QGuiApplication::clipboard()->image();
    if (image.isNull()) {
        QMessageBox::information(this, tr("Paste"), tr("Clipboard does not contain an image."));
        return;
    }

    if (m_canvas->pasteImage(image)) {
        m_isModified = true;
        updateTitle();
        statusBar()->showMessage(tr("Pasted clipboard image as a new layer"), 2000);
    }
}

void MainWindow::selectAll()
{
    statusBar()->showMessage(tr("Selection tools are still basic; use Copy to copy the full canvas."), 3000);
}

void MainWindow::deselectAll() { m_canvas->clearSelection(); }

// View menu 
void MainWindow::zoomIn() { m_canvas->zoomIn(); }
void MainWindow::zoomOut() { m_canvas->zoomOut(); }
void MainWindow::zoomFit() { m_canvas->zoomToFit(); }
void MainWindow::zoomActual() { m_canvas->zoomToActual(); }
void MainWindow::toggleGrid() { m_canvas->setGridVisible(m_gridAction->isChecked()); }
void MainWindow::toggleRulers() { m_canvas->setRulersVisible(m_rulersAction->isChecked()); }

void MainWindow::resizeCanvas()
{
    const QSize currentSize = m_canvas->getDocumentSize();
    bool okWidth = false;
    bool okHeight = false;
    const int newWidth = QInputDialog::getInt(this, tr("Resize Canvas"), tr("Width:"), currentSize.width(), 1, 10000, 1, &okWidth);
    if (!okWidth) {
        return;
    }

    const int newHeight = QInputDialog::getInt(this, tr("Resize Canvas"), tr("Height:"), currentSize.height(), 1, 10000, 1, &okHeight);
    if (!okHeight) {
        return;
    }

    if (m_canvas->resizeDocument(QSize(newWidth, newHeight))) {
        m_isModified = true;
        updateTitle();
        statusBar()->showMessage(tr("Canvas resized to %1 x %2").arg(newWidth).arg(newHeight), 2500);
    }
}

void MainWindow::cropCanvas()
{
    QImage image = m_canvas->getCompositeImage();
    if (image.isNull()) {
        return;
    }

    QRect bounds;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(image.pixel(x, y)) > 0) {
                bounds = bounds.isNull() ? QRect(x, y, 1, 1) : bounds.united(QRect(x, y, 1, 1));
            }
        }
    }

    if (bounds.isNull()) {
        QMessageBox::information(this, tr("Crop to Content"), tr("There are no visible pixels to crop."));
        return;
    }

    const QSize currentSize = m_canvas->getDocumentSize();
    if (bounds.size() == currentSize) {
        statusBar()->showMessage(tr("Canvas already fits the visible content"), 2000);
        return;
    }

    if (m_canvas->cropDocument(bounds)) {
        m_isModified = true;
        updateTitle();
        statusBar()->showMessage(tr("Canvas cropped to visible content"), 2500);
    }
}

void MainWindow::rotateImage()
{
    if (m_canvas->rotateDocument90(true)) {
        m_isModified = true;
        updateTitle();
        statusBar()->showMessage(tr("Image rotated 90 degrees clockwise"), 2000);
    }
}

void MainWindow::flipHorizontal()
{
    if (m_canvas->flipDocument(true, false)) {
        m_isModified = true;
        updateTitle();
        statusBar()->showMessage(tr("Image flipped horizontally"), 2000);
    }
}

void MainWindow::flipVertical()
{
    if (m_canvas->flipDocument(false, true)) {
        m_isModified = true;
        updateTitle();
        statusBar()->showMessage(tr("Image flipped vertically"), 2000);
    }
}

// Layer menu
void MainWindow::newLayer()
{
    m_canvas->getLayerManager()->addLayer();
    m_isModified = true;
    updateTitle();
}

void MainWindow::duplicateLayer()
{
    m_canvas->getLayerManager()->duplicateCurrentLayer();
    m_isModified = true;
    updateTitle();
}

void MainWindow::deleteLayer()
{
    m_canvas->getLayerManager()->deleteCurrentLayer();
    m_isModified = true;
    updateTitle();
}

void MainWindow::mergeDown()
{
    m_canvas->getLayerManager()->mergeDown();
    m_isModified = true;
    updateTitle();
}

void MainWindow::flattenImage()
{
    m_canvas->getLayerManager()->flattenImage();
    m_isModified = true;
    updateTitle();
}

void MainWindow::applyBlur()
{
    bool ok = false;
    const int radius = QInputDialog::getInt(this, tr("Blur"), tr("Radius:"), 5, 1, 50, 1, &ok);
    if (!ok) {
        return;
    }

    BlurFilter filter(radius);
    if (m_canvas->applyFilterToCurrentLayer(filter)) {
        m_isModified = true;
        updateTitle();
        statusBar()->showMessage(tr("Blur applied to current layer"), 2000);
    }
}

void MainWindow::applySharpen()
{
    bool ok = false;
    const double amount = QInputDialog::getDouble(this, tr("Sharpen"), tr("Amount:"), 1.0, 0.1, 5.0, 1, &ok);
    if (!ok) {
        return;
    }

    SharpenFilter filter(amount);
    if (m_canvas->applyFilterToCurrentLayer(filter)) {
        m_isModified = true;
        updateTitle();
        statusBar()->showMessage(tr("Sharpen applied to current layer"), 2000);
    }
}

void MainWindow::adjustBrightness()
{
    bool ok = false;
    const int brightness = QInputDialog::getInt(this, tr("Brightness"), tr("Brightness:"), 0, -255, 255, 1, &ok);
    if (!ok) {
        return;
    }

    ColorAdjustFilter filter;
    filter.setBrightness(brightness);
    if (m_canvas->applyFilterToCurrentLayer(filter)) {
        m_isModified = true;
        updateTitle();
        statusBar()->showMessage(tr("Brightness adjusted on current layer"), 2000);
    }
}

void MainWindow::adjustContrast()
{
    bool ok = false;
    const int contrast = QInputDialog::getInt(this, tr("Contrast"), tr("Contrast:"), 0, -100, 100, 1, &ok);
    if (!ok) {
        return;
    }

    ColorAdjustFilter filter;
    filter.setContrast(contrast);
    if (m_canvas->applyFilterToCurrentLayer(filter)) {
        m_isModified = true;
        updateTitle();
        statusBar()->showMessage(tr("Contrast adjusted on current layer"), 2000);
    }
}

void MainWindow::adjustHueSaturation()
{
    bool hueOk = false;
    bool satOk = false;
    const int hue = QInputDialog::getInt(this, tr("Hue / Saturation"), tr("Hue shift:"), 0, -180, 180, 1, &hueOk);
    if (!hueOk) {
        return;
    }

    const int saturation = QInputDialog::getInt(this, tr("Hue / Saturation"), tr("Saturation:"), 0, -100, 100, 1, &satOk);
    if (!satOk) {
        return;
    }

    ColorAdjustFilter filter;
    filter.setHue(hue);
    filter.setSaturation(saturation);
    if (m_canvas->applyFilterToCurrentLayer(filter)) {
        m_isModified = true;
        updateTitle();
        statusBar()->showMessage(tr("Hue and saturation adjusted on current layer"), 2000);
    }
}

// Settings and Help
void MainWindow::showPreferences()
{
    PreferencesDialog dialog(this);
    dialog.exec();
}

void MainWindow::showAbout()
{
    AboutDialog dialog(this);
    dialog.exec();
}

void MainWindow::showHelp()
{
    QMessageBox::information(this, tr("Help"),
        tr("Drawing App v1.0\n\n"
           "Tool Shortcuts:\n"
           "B - Brush Tool\n"
           "P - Pen Tool\n"
           "N - Pencil Tool\n"
           "E - Eraser Tool\n"
           "L - Line Tool\n"
           "R - Rectangle Tool\n"
           "O - Ellipse Tool\n"
           "S - Select Tool\n"
           "T - Text Tool\n"
           "F - Fill Tool\n"
           "A - Spray Tool\n"
           "C - Calligraphy Tool\n\n"
           "File Operations:\n"
           "Ctrl+N - New Document\n"
           "Ctrl+O - Open\n"
           "Ctrl+S - Save\n"
           "Ctrl+Shift+S - Save As\n\n"
           "Edit Operations:\n"
           "Ctrl+Z - Undo\n"
           "Ctrl+Y - Redo\n"
           "Ctrl+D - Deselect\n\n"
           "View Operations:\n"
           "Ctrl++ - Zoom In\n"
           "Ctrl+- - Zoom Out\n"
           "Ctrl+0 - Zoom to Fit\n"
           "Ctrl+1 - Actual Size\n"
           "Ctrl+Wheel - Zoom\n"
           "Shift+Drag / Middle Mouse - Pan\n\n"
           "Layer Operations:\n"
           "Ctrl+Shift+N - New Layer\n"
           "Ctrl+E - Merge Down\n\n"
           "Brush Adjustments:\n"
           "[ - Decrease Brush Size\n"
           "] - Increase Brush Size"));
}

void MainWindow::selectTool()
{
    QAction *action = qobject_cast<QAction*>(sender());
    
    if (!action) {
        action = m_toolActionGroup->checkedAction();
    }
    
    if (!action) return;
    
    Tool *tool = nullptr;
    
    if (action == m_brushAction) tool = new BrushTool(m_canvas);
    else if (action == m_penAction) tool = new PenTool(m_canvas);
    else if (action == m_pencilAction) tool = new PencilTool(m_canvas);
    else if (action == m_eraserAction) tool = new EraserTool(m_canvas);
    else if (action == m_lineAction) tool = new LineTool(m_canvas);
    else if (action == m_rectAction) tool = new RectangleTool(m_canvas);
    else if (action == m_ellipseAction) tool = new EllipseTool(m_canvas);
    else if (action == m_polygonAction) tool = new PolygonTool(m_canvas);
    else if (action == m_selectAction) tool = new SelectTool(m_canvas);
    else if (action == m_textAction) tool = new TextTool(m_canvas);
    else if (action == m_fillAction) tool = new FillTool(m_canvas);
    else if (action == m_sprayAction) tool = new SprayTool(m_canvas);
    else if (action == m_calligraphyAction) tool = new CalligraphyTool(m_canvas);
    
    if (tool) {
        m_canvas->setCurrentTool(tool);
        m_toolOptionsWidget->setTool(tool);
        statusBar()->showMessage(tr("Tool: %1").arg(tool->getName()), 2000);
    }
}

void MainWindow::updateTitle()
{
    QString title = "Drawing App";
    if (!m_currentFilePath.isEmpty()) {
        QFileInfo fileInfo(m_currentFilePath);
        title = fileInfo.fileName() + " - " + title;
    } else {
        title = "Untitled - " + title;
    }
    if (m_isModified) {
        title += " *";
    }
    setWindowTitle(title);
}

void MainWindow::updateStatusBar()
{
    QPoint pos = m_canvas->getCursorPosition();
    qreal zoom = m_canvas->getZoomLevel();
    statusBar()->showMessage(tr("Position: %1, %2 | Zoom: %3%")
        .arg(pos.x()).arg(pos.y()).arg(zoom * 100, 0, 'f', 0));
}

void MainWindow::updateUndoRedoActions()
{
    m_undoAction->setEnabled(m_commandHistory->canUndo());
    m_redoAction->setEnabled(m_commandHistory->canRedo());
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_isModified) {
        QMessageBox::StandardButton reply = QMessageBox::question(this,
            tr("Unsaved Changes"),
            tr("Do you want to save your changes?"),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        
        if (reply == QMessageBox::Save) {
            saveDocument();
            if (m_isModified) {
                event->ignore();
                return;
            }
        } else if (reply == QMessageBox::Cancel) {
            event->ignore();
            return;
        }
    }
    
    saveSettings();
    event->accept();
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_BracketLeft) {
        Tool *tool = m_canvas->getCurrentTool();
        if (tool) {
            int newSize = qMax(1, tool->getSize() - 5);
            tool->setSize(newSize);
            m_toolOptionsWidget->setTool(tool);
            statusBar()->showMessage(tr("Brush Size: %1").arg(newSize), 1000);
            m_canvas->update();
        }
        event->accept();
    } else if (event->key() == Qt::Key_BracketRight) {
        Tool *tool = m_canvas->getCurrentTool();
        if (tool) {
            int newSize = qMin(500, tool->getSize() + 5);
            tool->setSize(newSize);
            m_toolOptionsWidget->setTool(tool);
            statusBar()->showMessage(tr("Brush Size: %1").arg(newSize), 1000);
            m_canvas->update();
        }
        event->accept();
    } else {
        QMainWindow::keyPressEvent(event);
    }
}

void MainWindow::loadSettings()
{
    QSettings settings("DrawingApp", "DrawingApp");
    restoreGeometry(settings.value("geometry").toByteArray());
    restoreState(settings.value("windowState").toByteArray());
}

void MainWindow::saveSettings()
{
    QSettings settings("DrawingApp", "DrawingApp");
    settings.setValue("geometry", saveGeometry());
    settings.setValue("windowState", saveState());
}
