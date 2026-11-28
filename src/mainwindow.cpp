#include "mainwindow.h"

#include "canvas.h"
#include "colorpicker.h"
#include "commandhistory.h"
#include "dialogs/aboutdialog.h"
#include "dialogs/canvassizedialog.h"
#include "dialogs/newdocumentdialog.h"
#include "dialogs/preferencesdialog.h"
#include "dialogs/shortcutsdialog.h"
#include "filters/blurfilter.h"
#include "filters/coloradjustfilter.h"
#include "filters/sharpenfilter.h"
#include "icons/iconlibrary.h"
#include "layermanager.h"
#include "thememanager.h"
#include "tools/brushtool.h"
#include "tools/calligraphytool.h"
#include "tools/ellipsetool.h"
#include "tools/erasertool.h"
#include "tools/eyedroppertool.h"
#include "tools/filltool.h"
#include "tools/linetool.h"
#include "tools/pentool.h"
#include "tools/penciltool.h"
#include "tools/polygontool.h"
#include "tools/rectangletool.h"
#include "tools/marqueetool.h"
#include "tools/selecttool.h"
#include "tools/spraytool.h"
#include "tools/texttool.h"
#include "widgets/brandmark.h"
#include "widgets/canvaspanel.h"
#include "widgets/layerwidget.h"
#include "widgets/titlebar.h"
#include "widgets/tooloptionswidget.h"
#include "widgets/toolpalette.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <windowsx.h>
#endif

#include <QApplication>
#include <QClipboard>
#include <QDockWidget>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QColorDialog>
#include <QFileDialog>
#include <QImageReader>
#include <QFileInfo>
#include <QGraphicsOpacityEffect>
#include <QFrame>
#include <QHBoxLayout>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QInputDialog>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPrintDialog>
#include <QPrinter>
#include <QPropertyAnimation>
#include <QScreen>
#include <QSettings>
#include <QShortcut>
#include <QSlider>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_canvas(nullptr)
    , m_toolDock(nullptr)
    , m_panelDock(nullptr)
    , m_panelStack(nullptr)
    , m_layerTab(nullptr)
    , m_colorTab(nullptr)
    , m_optionsTab(nullptr)
    , m_canvasTab(nullptr)
    , m_toolPalette(nullptr)
    , m_layerWidget(nullptr)
    , m_colorPicker(nullptr)
    , m_toolOptionsWidget(nullptr)
    , m_canvasPanel(nullptr)
    , m_mainToolBar(nullptr)
    , m_titleBar(nullptr)
    , m_menuBar(nullptr)
    , m_titleMenuButton(nullptr)
    , m_fileGroup(nullptr)
    , m_editGroup(nullptr)
    , m_brushGroup(nullptr)
    , m_fileDivider(nullptr)
    , m_editDivider(nullptr)
    , m_brushDivider(nullptr)
    , m_fileGroupAction(nullptr)
    , m_editGroupAction(nullptr)
    , m_panelsButtonAction(nullptr)
    , m_colorButton(nullptr)
    , m_symmetryButton(nullptr)
    , m_panelsButton(nullptr)
    , m_zoomValueButton(nullptr)
    , m_quickSizeSlider(nullptr)
    , m_quickOpacitySlider(nullptr)
    , m_quickSizeLabel(nullptr)
    , m_quickOpacityLabel(nullptr)
    , m_statusPosition(nullptr)
    , m_statusSize(nullptr)
    , m_statusZoom(nullptr)
    , m_compactMenu(nullptr)
    , m_commandHistory(nullptr)
    , m_isModified(false)
    , m_compactMode(false)
    , m_nativeFrameReady(false)
    , m_windowFadeDone(false)
{
    setWindowTitle(tr("Drawing App"));
    setWindowIcon(QIcon(QStringLiteral(":/icons/app.svg")));
    setWindowFlag(Qt::FramelessWindowHint, true);
    setWindowFlag(Qt::WindowSystemMenuHint, true);
    resize(1440, 920);

    m_canvas = new Canvas(this);
    setCentralWidget(m_canvas);

    m_commandHistory = new CommandHistory(this);
    m_canvas->setCommandHistory(m_commandHistory);

    createActions();
    registerShortcutActions();
    loadShortcutOverrides();
    createMenus();
    createTitleBar();
    createToolBars();
    createToolRail();
    createDockWidgets();
    createStatusBar();
    createCompactMenu();
    setupConnections();

    loadSettings();

    m_brushAction->setChecked(true);
    selectTool();

    updateTitle();
    updateUndoRedoActions();
    updateQuickControls();
    updateColorButton();
    updateSymmetryUi();

    QTimer::singleShot(0, this, [this]() {
        m_canvas->zoomToFit();
        updateZoomDisplay();
    });
}

MainWindow::~MainWindow()
{
    saveSettings();
}

QAction *MainWindow::createAction(const QString &text, const QString &iconName, const QKeySequence &shortcut)
{
    auto *action = new QAction(IconLibrary::toolIcon(iconName), text, this);
    if (!shortcut.isEmpty()) {
        action->setShortcut(shortcut);
    }

    QString tooltip = text;
    tooltip.remove(QLatin1Char('&'));
    if (!shortcut.isEmpty()) {
        tooltip.append(QStringLiteral("  (%1)").arg(shortcut.toString(QKeySequence::NativeText)));
    }
    action->setToolTip(tooltip);
    action->setStatusTip(tooltip);

    if (!iconName.isEmpty()) {
        m_actionIcons.append(qMakePair(action, iconName));
    }

    return action;
}

void MainWindow::createActions()
{
    m_newAction = createAction(tr("&New..."), QStringLiteral("new"), QKeySequence::New);
    connect(m_newAction, &QAction::triggered, this, &MainWindow::newDocument);

    m_openAction = createAction(tr("&Open..."), QStringLiteral("open"), QKeySequence::Open);
    connect(m_openAction, &QAction::triggered, this, &MainWindow::openDocument);

    m_placeImageAction = createAction(tr("Place &Image as Layer..."), QStringLiteral("image"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_O));
    connect(m_placeImageAction, &QAction::triggered, this, &MainWindow::placeImage);

    m_saveAction = createAction(tr("&Save"), QStringLiteral("save"), QKeySequence::Save);
    connect(m_saveAction, &QAction::triggered, this, &MainWindow::saveDocument);

    m_saveAsAction = createAction(tr("Save &As..."), QStringLiteral("save-as"), QKeySequence::SaveAs);
    connect(m_saveAsAction, &QAction::triggered, this, &MainWindow::saveDocumentAs);

    m_exportAction = createAction(tr("&Export Image..."), QStringLiteral("export"));
    connect(m_exportAction, &QAction::triggered, this, &MainWindow::exportImage);

    m_printAction = createAction(tr("&Print..."), QStringLiteral("print"), QKeySequence::Print);
    connect(m_printAction, &QAction::triggered, this, &MainWindow::print);

    m_exitAction = new QAction(tr("E&xit"), this);
    m_exitAction->setShortcut(QKeySequence::Quit);
    connect(m_exitAction, &QAction::triggered, this, &QWidget::close);

    m_undoAction = createAction(tr("&Undo"), QStringLiteral("undo"), QKeySequence(Qt::CTRL | Qt::Key_Z));
    m_undoAction->setShortcutContext(Qt::WindowShortcut);
    connect(m_undoAction, &QAction::triggered, this, &MainWindow::undo);

    m_redoAction = createAction(tr("&Redo"), QStringLiteral("redo"), QKeySequence(Qt::CTRL | Qt::Key_Y));
    m_redoAction->setShortcuts({QKeySequence(Qt::CTRL | Qt::Key_Y), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Z)});
    connect(m_redoAction, &QAction::triggered, this, &MainWindow::redo);

    m_cutAction = createAction(tr("Cu&t"), QStringLiteral("cut"), QKeySequence::Cut);
    connect(m_cutAction, &QAction::triggered, this, &MainWindow::cut);

    m_copyAction = createAction(tr("&Copy"), QStringLiteral("copy"), QKeySequence::Copy);
    connect(m_copyAction, &QAction::triggered, this, &MainWindow::copy);

    m_pasteAction = createAction(tr("&Paste"), QStringLiteral("paste"), QKeySequence::Paste);
    connect(m_pasteAction, &QAction::triggered, this, &MainWindow::paste);

    m_selectAllAction = new QAction(tr("Select &All"), this);
    m_selectAllAction->setShortcut(QKeySequence::SelectAll);
    connect(m_selectAllAction, &QAction::triggered, this, &MainWindow::selectAll);

    m_deselectAction = new QAction(tr("&Deselect"), this);
    m_deselectAction->setShortcuts({QKeySequence(Qt::CTRL | Qt::Key_D), QKeySequence(Qt::Key_Escape)});
    connect(m_deselectAction, &QAction::triggered, this, &MainWindow::deselectAll);

    m_invertSelectionAction = createAction(tr("&Invert Selection"), QStringLiteral("swap"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_I));
    connect(m_invertSelectionAction, &QAction::triggered, this, &MainWindow::invertSelection);

    m_clearLayerAction = createAction(tr("Clear &Layer"), QStringLiteral("eraser"), QKeySequence(Qt::Key_Delete));
    connect(m_clearLayerAction, &QAction::triggered, this, &MainWindow::clearLayer);

    m_zoomInAction = createAction(tr("Zoom &In"), QStringLiteral("zoom-in"), QKeySequence::ZoomIn);
    connect(m_zoomInAction, &QAction::triggered, this, &MainWindow::zoomIn);

    m_zoomOutAction = createAction(tr("Zoom &Out"), QStringLiteral("zoom-out"), QKeySequence::ZoomOut);
    connect(m_zoomOutAction, &QAction::triggered, this, &MainWindow::zoomOut);

    m_zoomFitAction = createAction(tr("Zoom to &Fit"), QStringLiteral("zoom-fit"), QKeySequence(Qt::CTRL | Qt::Key_0));
    connect(m_zoomFitAction, &QAction::triggered, this, &MainWindow::zoomFit);

    m_zoomActualAction = createAction(tr("&Actual Size"), QStringLiteral("image"), QKeySequence(Qt::CTRL | Qt::Key_1));
    connect(m_zoomActualAction, &QAction::triggered, this, &MainWindow::zoomActual);

    m_gridAction = createAction(tr("Show &Grid"), QStringLiteral("grid"));
    m_gridAction->setCheckable(true);
    connect(m_gridAction, &QAction::triggered, this, &MainWindow::toggleGrid);

    m_rulersAction = createAction(tr("Show &Rulers"), QStringLiteral("rulers"));
    m_rulersAction->setCheckable(true);
    connect(m_rulersAction, &QAction::triggered, this, &MainWindow::toggleRulers);

    m_backgroundGroup = new QActionGroup(this);
    m_backgroundTransparentAction = createAction(tr("&Transparent"), QStringLiteral("normal"));
    m_backgroundWhiteAction = createAction(tr("&White"), QStringLiteral("sun"));
    m_backgroundBlackAction = createAction(tr("&Black"), QStringLiteral("moon"));
    for (QAction *action : {m_backgroundTransparentAction, m_backgroundWhiteAction, m_backgroundBlackAction}) {
        action->setCheckable(true);
        m_backgroundGroup->addAction(action);
    }
    m_backgroundTransparentAction->setChecked(true);
    connect(m_backgroundTransparentAction, &QAction::triggered, this, [this]() { setCanvasBackground(Canvas::TransparentBackground); });
    connect(m_backgroundWhiteAction, &QAction::triggered, this, [this]() { setCanvasBackground(Canvas::WhiteBackground); });
    connect(m_backgroundBlackAction, &QAction::triggered, this, [this]() { setCanvasBackground(Canvas::BlackBackground); });

    m_fullScreenAction = createAction(tr("&Full Screen"), QStringLiteral("monitor"), QKeySequence(Qt::Key_F11));
    m_fullScreenAction->setCheckable(true);
    connect(m_fullScreenAction, &QAction::triggered, this, &MainWindow::toggleFullScreen);

    m_panelsAction = createAction(tr("Show &Panels"), QStringLiteral("panel"), QKeySequence(Qt::Key_F9));
    m_panelsAction->setCheckable(true);
    m_panelsAction->setChecked(true);
    connect(m_panelsAction, &QAction::triggered, this, [this](bool checked) {
        m_panelsButton->setChecked(checked);
    });

    m_compactAction = createAction(tr("&Compact Touch Layout"), QStringLiteral("touch"));
    m_compactAction->setCheckable(true);
    connect(m_compactAction, &QAction::triggered, this, &MainWindow::applyCompactMode);

    m_resizeAction = createAction(tr("Canvas &Size..."), QStringLiteral("crop"), QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_C));
    connect(m_resizeAction, &QAction::triggered, this, &MainWindow::resizeCanvas);

    m_cropAction = createAction(tr("&Crop to Content"), QStringLiteral("crop"));
    connect(m_cropAction, &QAction::triggered, this, &MainWindow::cropCanvas);

    m_rotateAction = createAction(tr("Rotate 90 Degrees &Clockwise"), QStringLiteral("rotate"));
    connect(m_rotateAction, &QAction::triggered, this, &MainWindow::rotateImage);

    m_flipHAction = createAction(tr("Flip &Horizontal"), QStringLiteral("flip-h"));
    connect(m_flipHAction, &QAction::triggered, this, &MainWindow::flipHorizontal);

    m_flipVAction = createAction(tr("Flip &Vertical"), QStringLiteral("flip-v"));
    connect(m_flipVAction, &QAction::triggered, this, &MainWindow::flipVertical);

    m_toolActionGroup = new QActionGroup(this);

    m_brushAction = createAction(tr("&Brush"), QStringLiteral("brush"), QKeySequence(Qt::Key_B));
    m_brushAction->setCheckable(true);
    m_toolActionGroup->addAction(m_brushAction);

    m_penAction = createAction(tr("&Pen"), QStringLiteral("pen"), QKeySequence(Qt::Key_P));
    m_penAction->setCheckable(true);
    m_toolActionGroup->addAction(m_penAction);

    m_pencilAction = createAction(tr("Pe&ncil"), QStringLiteral("pencil"), QKeySequence(Qt::Key_N));
    m_pencilAction->setCheckable(true);
    m_toolActionGroup->addAction(m_pencilAction);

    m_eraserAction = createAction(tr("&Eraser"), QStringLiteral("eraser"), QKeySequence(Qt::Key_E));
    m_eraserAction->setCheckable(true);
    m_toolActionGroup->addAction(m_eraserAction);

    m_lineAction = createAction(tr("&Line"), QStringLiteral("line"), QKeySequence(Qt::Key_L));
    m_lineAction->setCheckable(true);
    m_toolActionGroup->addAction(m_lineAction);

    m_rectAction = createAction(tr("&Rectangle"), QStringLiteral("rectangle"), QKeySequence(Qt::Key_R));
    m_rectAction->setCheckable(true);
    m_toolActionGroup->addAction(m_rectAction);

    m_ellipseAction = createAction(tr("Elli&pse"), QStringLiteral("ellipse"), QKeySequence(Qt::Key_O));
    m_ellipseAction->setCheckable(true);
    m_toolActionGroup->addAction(m_ellipseAction);

    m_polygonAction = createAction(tr("Pol&ygon"), QStringLiteral("polygon"), QKeySequence(Qt::Key_Y));
    m_polygonAction->setCheckable(true);
    m_toolActionGroup->addAction(m_polygonAction);

    m_marqueeAction = createAction(tr("Mar&quee"), QStringLiteral("marquee"), QKeySequence(Qt::Key_M));
    m_marqueeAction->setCheckable(true);
    m_toolActionGroup->addAction(m_marqueeAction);

    m_selectAction = createAction(tr("&Select"), QStringLiteral("select"), QKeySequence(Qt::Key_S));
    m_selectAction->setCheckable(true);
    m_toolActionGroup->addAction(m_selectAction);

    m_textAction = createAction(tr("&Text"), QStringLiteral("text"), QKeySequence(Qt::Key_T));
    m_textAction->setCheckable(true);
    m_toolActionGroup->addAction(m_textAction);

    m_fillAction = createAction(tr("Paint &Bucket"), QStringLiteral("bucket"), QKeySequence(Qt::Key_F));
    m_fillAction->setCheckable(true);
    m_toolActionGroup->addAction(m_fillAction);

    m_sprayAction = createAction(tr("S&pray"), QStringLiteral("spray"), QKeySequence(Qt::Key_A));
    m_sprayAction->setCheckable(true);
    m_toolActionGroup->addAction(m_sprayAction);

    m_calligraphyAction = createAction(tr("&Calligraphy"), QStringLiteral("calligraphy"), QKeySequence(Qt::Key_C));
    m_calligraphyAction->setCheckable(true);
    m_toolActionGroup->addAction(m_calligraphyAction);

    m_eyedropperAction = createAction(tr("E&yedropper"), QStringLiteral("eyedropper"), QKeySequence(Qt::Key_I));
    m_eyedropperAction->setCheckable(true);
    m_toolActionGroup->addAction(m_eyedropperAction);

    connect(m_toolActionGroup, &QActionGroup::triggered, this, &MainWindow::selectTool);

    m_symmetryGroup = new QActionGroup(this);
    m_symmetryOffAction = new QAction(tr("Off"), this);
    m_symmetryVerticalAction = new QAction(tr("Vertical Mirror"), this);
    m_symmetryHorizontalAction = new QAction(tr("Horizontal Mirror"), this);
    m_symmetryBothAction = new QAction(tr("Quad Mirror"), this);

    for (QAction *action : {m_symmetryOffAction, m_symmetryVerticalAction, m_symmetryHorizontalAction, m_symmetryBothAction}) {
        action->setCheckable(true);
        m_symmetryGroup->addAction(action);
    }
    m_symmetryOffAction->setChecked(true);

    connect(m_symmetryGroup, &QActionGroup::triggered, this, [this](QAction *action) {
        if (action == m_symmetryVerticalAction) {
            applySymmetry(Canvas::SymmetryVertical);
        } else if (action == m_symmetryHorizontalAction) {
            applySymmetry(Canvas::SymmetryHorizontal);
        } else if (action == m_symmetryBothAction) {
            applySymmetry(Canvas::SymmetryBoth);
        } else {
            applySymmetry(Canvas::SymmetryOff);
        }
    });

    m_newLayerAction = createAction(tr("&New Layer"), QStringLiteral("layer-add"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N));
    connect(m_newLayerAction, &QAction::triggered, this, &MainWindow::newLayer);

    m_duplicateLayerAction = createAction(tr("&Duplicate Layer"), QStringLiteral("copy"));
    connect(m_duplicateLayerAction, &QAction::triggered, this, &MainWindow::duplicateLayer);

    m_deleteLayerAction = createAction(tr("D&elete Layer"), QStringLiteral("layer-delete"));
    connect(m_deleteLayerAction, &QAction::triggered, this, &MainWindow::deleteLayer);

    m_mergeDownAction = createAction(tr("&Merge Down"), QStringLiteral("layer-merge"), QKeySequence(Qt::CTRL | Qt::Key_E));
    connect(m_mergeDownAction, &QAction::triggered, this, &MainWindow::mergeDown);

    m_flattenAction = createAction(tr("&Flatten Image"), QStringLiteral("image"));
    connect(m_flattenAction, &QAction::triggered, this, &MainWindow::flattenImage);

    m_blurAction = createAction(tr("&Blur..."), QStringLiteral("blur"));
    connect(m_blurAction, &QAction::triggered, this, &MainWindow::applyBlur);

    m_sharpenAction = createAction(tr("&Sharpen..."), QStringLiteral("sharpen"));
    connect(m_sharpenAction, &QAction::triggered, this, &MainWindow::applySharpen);

    m_brightnessAction = createAction(tr("Adjust &Brightness..."), QStringLiteral("brightness"));
    connect(m_brightnessAction, &QAction::triggered, this, &MainWindow::adjustBrightness);

    m_contrastAction = createAction(tr("Adjust &Contrast..."), QStringLiteral("contrast"));
    connect(m_contrastAction, &QAction::triggered, this, &MainWindow::adjustContrast);

    m_hueSatAction = createAction(tr("&Hue / Saturation..."), QStringLiteral("hue"));
    connect(m_hueSatAction, &QAction::triggered, this, &MainWindow::adjustHueSaturation);

    m_preferencesAction = createAction(tr("&Preferences..."), QStringLiteral("settings"), QKeySequence::Preferences);
    connect(m_preferencesAction, &QAction::triggered, this, &MainWindow::showPreferences);

    m_darkThemeAction = createAction(tr("&Dark Theme"), QStringLiteral("moon"));
    m_darkThemeAction->setCheckable(true);
    m_darkThemeAction->setChecked(true);
    connect(m_darkThemeAction, &QAction::triggered, this, [this]() {
        ThemeManager::instance()->setTheme(ThemeManager::DarkTheme);
    });

    m_lightThemeAction = createAction(tr("&Light Theme"), QStringLiteral("sun"));
    m_lightThemeAction->setCheckable(true);
    connect(m_lightThemeAction, &QAction::triggered, this, [this]() {
        ThemeManager::instance()->setTheme(ThemeManager::LightTheme);
    });

    m_systemThemeAction = createAction(tr("&System Theme"), QStringLiteral("monitor"));
    m_systemThemeAction->setCheckable(true);
    connect(m_systemThemeAction, &QAction::triggered, this, [this]() {
        ThemeManager::instance()->setTheme(ThemeManager::SystemTheme);
    });

    m_aboutAction = createAction(tr("&About"), QStringLiteral("info"));
    connect(m_aboutAction, &QAction::triggered, this, &MainWindow::showAbout);

    m_helpAction = createAction(tr("&Shortcuts and Help"), QStringLiteral("help"), QKeySequence::HelpContents);
    connect(m_helpAction, &QAction::triggered, this, &MainWindow::showHelp);
}

void MainWindow::createMenus()
{
    m_menuBar = new QMenuBar(this);
    m_menuBar->setNativeMenuBar(false);

    QMenu *fileMenu = m_menuBar->addMenu(tr("&File"));
    fileMenu->addAction(m_newAction);
    fileMenu->addAction(m_openAction);
    fileMenu->addAction(m_placeImageAction);
    fileMenu->addSeparator();
    fileMenu->addAction(m_saveAction);
    fileMenu->addAction(m_saveAsAction);
    fileMenu->addAction(m_exportAction);
    fileMenu->addSeparator();
    fileMenu->addAction(m_printAction);
    fileMenu->addSeparator();
    fileMenu->addAction(m_exitAction);

    QMenu *editMenu = m_menuBar->addMenu(tr("&Edit"));
    editMenu->addAction(m_undoAction);
    editMenu->addAction(m_redoAction);
    editMenu->addSeparator();
    editMenu->addAction(m_cutAction);
    editMenu->addAction(m_copyAction);
    editMenu->addAction(m_pasteAction);
    editMenu->addAction(m_clearLayerAction);
    editMenu->addSeparator();
    editMenu->addAction(m_selectAllAction);
    editMenu->addAction(m_deselectAction);
    editMenu->addAction(m_invertSelectionAction);

    QMenu *viewMenu = m_menuBar->addMenu(tr("&View"));
    viewMenu->addAction(m_zoomInAction);
    viewMenu->addAction(m_zoomOutAction);
    viewMenu->addAction(m_zoomFitAction);
    viewMenu->addAction(m_zoomActualAction);
    viewMenu->addSeparator();
    viewMenu->addAction(m_gridAction);
    viewMenu->addAction(m_rulersAction);
    QMenu *backgroundMenu = viewMenu->addMenu(tr("Canvas &Background"));
    backgroundMenu->addAction(m_backgroundTransparentAction);
    backgroundMenu->addAction(m_backgroundWhiteAction);
    backgroundMenu->addAction(m_backgroundBlackAction);
    viewMenu->addSeparator();
    viewMenu->addAction(m_panelsAction);
    viewMenu->addAction(m_compactAction);
    viewMenu->addSeparator();
    viewMenu->addAction(m_fullScreenAction);

    QMenu *layerMenu = m_menuBar->addMenu(tr("&Layer"));
    layerMenu->addAction(m_newLayerAction);
    layerMenu->addAction(m_duplicateLayerAction);
    layerMenu->addAction(m_deleteLayerAction);
    layerMenu->addSeparator();
    layerMenu->addAction(m_mergeDownAction);
    layerMenu->addAction(m_flattenAction);

    QMenu *imageMenu = m_menuBar->addMenu(tr("&Image"));
    imageMenu->addAction(m_placeImageAction);
    imageMenu->addSeparator();
    imageMenu->addAction(m_resizeAction);
    imageMenu->addAction(m_cropAction);
    imageMenu->addSeparator();
    imageMenu->addAction(m_rotateAction);
    imageMenu->addAction(m_flipHAction);
    imageMenu->addAction(m_flipVAction);

    QMenu *filtersMenu = m_menuBar->addMenu(tr("F&ilters"));
    filtersMenu->addAction(m_blurAction);
    filtersMenu->addAction(m_sharpenAction);
    filtersMenu->addSeparator();
    filtersMenu->addAction(m_brightnessAction);
    filtersMenu->addAction(m_contrastAction);
    filtersMenu->addAction(m_hueSatAction);

    QMenu *toolsMenu = m_menuBar->addMenu(tr("&Tools"));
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
    toolsMenu->addAction(m_fillAction);
    toolsMenu->addAction(m_eyedropperAction);
    toolsMenu->addAction(m_sprayAction);
    toolsMenu->addAction(m_calligraphyAction);
    toolsMenu->addAction(m_textAction);
    toolsMenu->addAction(m_marqueeAction);
    toolsMenu->addAction(m_selectAction);
    toolsMenu->addSeparator();

    QMenu *symmetryMenu = toolsMenu->addMenu(tr("&Symmetry"));
    symmetryMenu->addAction(m_symmetryOffAction);
    symmetryMenu->addAction(m_symmetryVerticalAction);
    symmetryMenu->addAction(m_symmetryHorizontalAction);
    symmetryMenu->addAction(m_symmetryBothAction);

    QMenu *themeMenu = toolsMenu->addMenu(tr("T&heme"));
    themeMenu->addAction(m_darkThemeAction);
    themeMenu->addAction(m_lightThemeAction);
    themeMenu->addAction(m_systemThemeAction);

    toolsMenu->addSeparator();
    toolsMenu->addAction(m_preferencesAction);

    QMenu *helpMenu = m_menuBar->addMenu(tr("&Help"));
    helpMenu->addAction(m_helpAction);
    helpMenu->addSeparator();
    helpMenu->addAction(m_aboutAction);
}

void MainWindow::createTitleBar()
{
    m_titleBar = new TitleBar(this);

    m_titleBar->menuLayout()->addWidget(m_menuBar);

    m_titleMenuButton = new QToolButton(m_titleBar);
    m_titleMenuButton->setObjectName(QStringLiteral("menuButton"));
    m_titleMenuButton->setIcon(IconLibrary::icon(QStringLiteral("menu")));
    m_titleMenuButton->setText(tr("Menu"));
    m_titleMenuButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_titleMenuButton->setPopupMode(QToolButton::InstantPopup);
    m_titleMenuButton->setCursor(Qt::PointingHandCursor);
    m_titleMenuButton->setFixedHeight(28);
    m_titleMenuButton->hide();
    m_titleBar->menuLayout()->addWidget(m_titleMenuButton);

    setMenuWidget(m_titleBar);

    connect(m_titleBar, &TitleBar::minimizeRequested, this, [this]() {
        showMinimized();
    });
    connect(m_titleBar, &TitleBar::maximizeRequested, this, [this]() {
        if (isMaximized()) {
            showNormal();
        } else {
            showMaximized();
        }
    });
    connect(m_titleBar, &TitleBar::closeRequested, this, [this]() {
        close();
    });
}

void MainWindow::createToolBars()
{
    m_mainToolBar = addToolBar(tr("Main"));
    m_mainToolBar->setObjectName(QStringLiteral("mainToolBar"));
    m_mainToolBar->setMovable(false);
    m_mainToolBar->setFloatable(false);
    m_mainToolBar->setIconSize(QSize(18, 18));
    m_mainToolBar->setToolButtonStyle(Qt::ToolButtonIconOnly);

    const auto addDivider = [this]() {
        auto *line = new QFrame(m_mainToolBar);
        line->setObjectName(QStringLiteral("headerDivider"));
        line->setAttribute(Qt::WA_StyledBackground, true);
        line->setFixedSize(1, 20);
        return m_mainToolBar->addWidget(line);
    };

    m_fileGroup = new QFrame(m_mainToolBar);
    m_fileGroup->setObjectName(QStringLiteral("fileGroup"));
    auto *fileLayout = new QHBoxLayout(m_fileGroup);
    fileLayout->setContentsMargins(2, 2, 2, 2);
    fileLayout->setSpacing(0);

    const auto addFileButton = [this, fileLayout](QAction *action, const QString &tooltip) {
        auto *button = new QToolButton(m_fileGroup);
        button->setDefaultAction(action);
        button->setToolTip(tooltip);
        button->setFixedSize(32, 28);
        button->setIconSize(QSize(17, 17));
        button->setCursor(Qt::PointingHandCursor);
        fileLayout->addWidget(button);
    };

    addFileButton(m_newAction, tr("New (Ctrl+N)"));
    addFileButton(m_openAction, tr("Open (Ctrl+O)"));
    addFileButton(m_saveAction, tr("Save (Ctrl+S)"));

    m_fileGroup->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    m_fileGroupAction = m_mainToolBar->addWidget(m_fileGroup);
    m_fileDivider = addDivider();

    m_editGroup = new QWidget(m_mainToolBar);
    auto *editLayout = new QHBoxLayout(m_editGroup);
    editLayout->setContentsMargins(0, 0, 0, 0);
    editLayout->setSpacing(2);

    const auto addEditButton = [this, editLayout](QAction *action) {
        auto *button = new QToolButton(m_editGroup);
        button->setDefaultAction(action);
        button->setFixedSize(30, 30);
        button->setIconSize(QSize(18, 18));
        editLayout->addWidget(button);
    };

    addEditButton(m_undoAction);
    addEditButton(m_redoAction);
    m_editGroup->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    m_editGroupAction = m_mainToolBar->addWidget(m_editGroup);
    m_editDivider = addDivider();

    m_brushGroup = new QWidget(m_mainToolBar);
    auto *brushLayout = new QHBoxLayout(m_brushGroup);
    brushLayout->setContentsMargins(0, 0, 0, 0);
    brushLayout->setSpacing(7);

    const QColor muted = ThemeManager::instance()->textSecondaryColor();

    auto *sizeIcon = new QLabel(m_brushGroup);
    sizeIcon->setPixmap(IconLibrary::pixmap(QStringLiteral("brush"), muted, 15));
    sizeIcon->setToolTip(tr("Brush size"));
    brushLayout->addWidget(sizeIcon);

    m_quickSizeSlider = new QSlider(Qt::Horizontal, m_brushGroup);
    m_quickSizeSlider->setRange(1, 300);
    m_quickSizeSlider->setValue(20);
    m_quickSizeSlider->setFixedWidth(92);
    m_quickSizeSlider->setToolTip(tr("Brush size ([ and ] to adjust)"));
    brushLayout->addWidget(m_quickSizeSlider);

    m_quickSizeLabel = new QLabel(QStringLiteral("20"), m_brushGroup);
    m_quickSizeLabel->setObjectName(QStringLiteral("toolValue"));
    m_quickSizeLabel->setFixedWidth(24);
    m_quickSizeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    brushLayout->addWidget(m_quickSizeLabel);

    auto *opacityIcon = new QLabel(m_brushGroup);
    opacityIcon->setPixmap(IconLibrary::pixmap(QStringLiteral("contrast"), muted, 15));
    opacityIcon->setToolTip(tr("Opacity"));
    brushLayout->addWidget(opacityIcon);

    m_quickOpacitySlider = new QSlider(Qt::Horizontal, m_brushGroup);
    m_quickOpacitySlider->setRange(1, 100);
    m_quickOpacitySlider->setValue(100);
    m_quickOpacitySlider->setFixedWidth(68);
    m_quickOpacitySlider->setToolTip(tr("Tool opacity"));
    brushLayout->addWidget(m_quickOpacitySlider);

    m_quickOpacityLabel = new QLabel(QStringLiteral("100%"), m_brushGroup);
    m_quickOpacityLabel->setObjectName(QStringLiteral("toolValue"));
    m_quickOpacityLabel->setFixedWidth(36);
    m_quickOpacityLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    brushLayout->addWidget(m_quickOpacityLabel);

    m_brushGroup->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    m_mainToolBar->addWidget(m_brushGroup);
    m_brushDivider = addDivider();

    m_colorButton = new QToolButton(m_mainToolBar);
    m_colorButton->setToolTip(tr("Primary color"));
    m_colorButton->setFixedSize(30, 30);
    m_colorButton->setIconSize(QSize(22, 22));
    m_colorButton->setCursor(Qt::PointingHandCursor);
    connect(m_colorButton, &QToolButton::clicked, this, [this]() {
        const QColor color = QColorDialog::getColor(m_canvas->getPrimaryColor(), this, tr("Primary Color"));
        if (color.isValid()) {
            m_canvas->setPrimaryColor(color);
            m_colorPicker->setColor(color);
            updateColorButton();
            m_toolOptionsWidget->refresh();
        }
    });
    m_mainToolBar->addWidget(m_colorButton);

    m_symmetryButton = new QToolButton(m_mainToolBar);
    m_symmetryButton->setIcon(IconLibrary::icon(QStringLiteral("mirror")));
    m_symmetryButton->setPopupMode(QToolButton::InstantPopup);
    m_symmetryButton->setFixedSize(30, 30);
    m_symmetryButton->setCursor(Qt::PointingHandCursor);
    m_symmetryButton->setToolTip(tr("Symmetry"));
    auto *symmetryMenu = new QMenu(m_symmetryButton);
    symmetryMenu->addAction(m_symmetryOffAction);
    symmetryMenu->addAction(m_symmetryVerticalAction);
    symmetryMenu->addAction(m_symmetryHorizontalAction);
    symmetryMenu->addAction(m_symmetryBothAction);
    m_symmetryButton->setMenu(symmetryMenu);
    m_mainToolBar->addWidget(m_symmetryButton);

    auto *spacer = new QWidget(m_mainToolBar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_mainToolBar->addWidget(spacer);

    m_mainToolBar->addAction(m_zoomOutAction);

    m_zoomValueButton = new QToolButton(m_mainToolBar);
    m_zoomValueButton->setText(QStringLiteral("100%"));
    m_zoomValueButton->setToolTip(tr("Zoom to fit"));
    m_zoomValueButton->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_zoomValueButton->setFixedWidth(54);
    m_zoomValueButton->setCursor(Qt::PointingHandCursor);
    QFont zoomFont(ThemeManager::instance()->monoFontFamily());
    zoomFont.setPointSize(9);
    m_zoomValueButton->setFont(zoomFont);
    connect(m_zoomValueButton, &QToolButton::clicked, this, &MainWindow::zoomFit);
    m_mainToolBar->addWidget(m_zoomValueButton);

    m_mainToolBar->addAction(m_zoomInAction);

    m_panelsButton = new QToolButton(m_mainToolBar);
    m_panelsButton->setObjectName(QStringLiteral("panelToggle"));
    m_panelsButton->setIcon(IconLibrary::icon(QStringLiteral("panel")));
    m_panelsButton->setToolTip(tr("Show or hide panels (F9)"));
    m_panelsButton->setCheckable(true);
    m_panelsButton->setChecked(true);
    m_panelsButton->setFixedSize(30, 30);
    m_panelsButton->setCursor(Qt::PointingHandCursor);
    connect(m_panelsButton, &QToolButton::toggled, this, &MainWindow::togglePanels);
    m_panelsButtonAction = m_mainToolBar->addWidget(m_panelsButton);
}

void MainWindow::createToolRail()
{
    m_toolDock = new QDockWidget(tr("Tools"), this);
    m_toolDock->setObjectName(QStringLiteral("ToolDock"));
    m_toolDock->setFeatures(QDockWidget::NoDockWidgetFeatures);
    m_toolDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::BottomDockWidgetArea);

    m_toolPalette = new ToolPalette(m_toolDock);
    m_toolPalette->setColumns(1);
    m_toolPalette->setButtonSize(40);
    m_toolPalette->addTool(m_brushAction);
    m_toolPalette->addTool(m_penAction);
    m_toolPalette->addTool(m_pencilAction);
    m_toolPalette->addTool(m_eraserAction);
    m_toolPalette->addSeparator();
    m_toolPalette->addTool(m_sprayAction);
    m_toolPalette->addTool(m_calligraphyAction);
    m_toolPalette->addSeparator();
    m_toolPalette->addTool(m_lineAction);
    m_toolPalette->addTool(m_rectAction);
    m_toolPalette->addTool(m_ellipseAction);
    m_toolPalette->addTool(m_polygonAction);
    m_toolPalette->addSeparator();
    m_toolPalette->addTool(m_fillAction);
    m_toolPalette->addTool(m_eyedropperAction);
    m_toolPalette->addSeparator();
    m_toolPalette->addTool(m_textAction);
    m_toolPalette->addTool(m_marqueeAction);
    m_toolPalette->addTool(m_selectAction);

    m_toolDock->setWidget(m_toolPalette);
    auto *titleSpacer = new QWidget(m_toolDock);
    titleSpacer->setFixedHeight(0);
    m_toolDock->setTitleBarWidget(titleSpacer);
    addDockWidget(Qt::LeftDockWidgetArea, m_toolDock);
    m_toolDock->setMinimumWidth(58);
    m_toolDock->setMaximumWidth(66);
}

void MainWindow::createDockWidgets()
{
    m_panelDock = new QDockWidget(tr("Panels"), this);
    m_panelDock->setObjectName(QStringLiteral("PanelDock"));
    m_panelDock->setFeatures(QDockWidget::NoDockWidgetFeatures);
    m_panelDock->setMinimumWidth(296);
    m_panelDock->setMaximumWidth(360);

    m_layerWidget = new LayerWidget(m_canvas->getLayerManager(), this);
    m_colorPicker = new ColorPicker(this);
    m_toolOptionsWidget = new ToolOptionsWidget(this);
    m_toolOptionsWidget->setCanvas(m_canvas);
    m_canvasPanel = new CanvasPanel(this);

    auto *panel = new QWidget(m_panelDock);
    panel->setObjectName(QStringLiteral("panelBody"));
    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(0, 0, 0, 0);
    panelLayout->setSpacing(0);

    auto *tabs = new QWidget(panel);
    tabs->setObjectName(QStringLiteral("panelTabs"));
    auto *tabLayout = new QHBoxLayout(tabs);
    tabLayout->setContentsMargins(8, 6, 8, 0);
    tabLayout->setSpacing(2);

    auto *tabGroup = new QButtonGroup(this);
    tabGroup->setExclusive(true);

    const auto addTab = [this, tabs, tabLayout, tabGroup](const QString &text, int index) {
        auto *button = new QToolButton(tabs);
        button->setObjectName(QStringLiteral("panelTab"));
        button->setText(text);
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        button->setFixedHeight(30);
        tabLayout->addWidget(button);
        tabGroup->addButton(button, index);
        connect(button, &QToolButton::clicked, this, [this, index]() {
            showPanelPage(index);
        });
        return button;
    };

    m_layerTab = addTab(tr("Layers"), 0);
    m_colorTab = addTab(tr("Color"), 1);
    m_optionsTab = addTab(tr("Properties"), 2);
    m_canvasTab = addTab(tr("Canvas"), 3);
    m_layerTab->setChecked(true);

    m_panelStack = new QStackedWidget(panel);
    m_panelStack->setObjectName(QStringLiteral("panelStack"));
    m_panelStack->addWidget(m_layerWidget);
    m_panelStack->addWidget(m_colorPicker);
    m_panelStack->addWidget(m_toolOptionsWidget);
    m_panelStack->addWidget(m_canvasPanel);

    panelLayout->addWidget(tabs);
    panelLayout->addWidget(m_panelStack, 1);

    m_panelDock->setWidget(panel);

    auto *titleBar = new QWidget(m_panelDock);
    titleBar->setFixedHeight(0);
    m_panelDock->setTitleBarWidget(titleBar);

    addDockWidget(Qt::RightDockWidgetArea, m_panelDock);
}

void MainWindow::createStatusBar()
{
    statusBar()->showMessage(tr("Ready"));

    m_statusSize = new QLabel(this);
    m_statusPosition = new QLabel(this);
    m_statusZoom = new QLabel(this);
    m_statusZoom->setObjectName(QStringLiteral("statusZoom"));

    statusBar()->addPermanentWidget(m_statusSize);
    statusBar()->addPermanentWidget(m_statusPosition);
    statusBar()->addPermanentWidget(m_statusZoom);

    m_statusPosition->setText(tr("x 0  y 0"));
    m_statusSize->setText(QStringLiteral("1080 x 1080"));
    m_statusZoom->setText(QStringLiteral("100%"));
}

void MainWindow::createCompactMenu()
{
    m_compactMenu = new QMenu(this);

    QMenu *fileMenu = m_compactMenu->addMenu(tr("File"));
    fileMenu->addAction(m_newAction);
    fileMenu->addAction(m_openAction);
    fileMenu->addAction(m_placeImageAction);
    fileMenu->addAction(m_saveAction);
    fileMenu->addAction(m_saveAsAction);
    fileMenu->addAction(m_exportAction);
    fileMenu->addSeparator();
    fileMenu->addAction(m_printAction);

    QMenu *editMenu = m_compactMenu->addMenu(tr("Edit"));
    editMenu->addAction(m_undoAction);
    editMenu->addAction(m_redoAction);
    editMenu->addAction(m_clearLayerAction);
    editMenu->addAction(m_selectAllAction);
    editMenu->addAction(m_deselectAction);
    editMenu->addAction(m_invertSelectionAction);

    QMenu *viewMenu = m_compactMenu->addMenu(tr("View"));
    viewMenu->addAction(m_zoomInAction);
    viewMenu->addAction(m_zoomOutAction);
    viewMenu->addAction(m_zoomFitAction);
    viewMenu->addAction(m_zoomActualAction);
    viewMenu->addAction(m_gridAction);
    viewMenu->addAction(m_rulersAction);
    QMenu *compactBackgroundMenu = viewMenu->addMenu(tr("Canvas &Background"));
    compactBackgroundMenu->addAction(m_backgroundTransparentAction);
    compactBackgroundMenu->addAction(m_backgroundWhiteAction);
    compactBackgroundMenu->addAction(m_backgroundBlackAction);
    viewMenu->addAction(m_panelsAction);
    viewMenu->addAction(m_compactAction);
    viewMenu->addAction(m_fullScreenAction);

    QMenu *layerMenu = m_compactMenu->addMenu(tr("Layer"));
    layerMenu->addAction(m_newLayerAction);
    layerMenu->addAction(m_duplicateLayerAction);
    layerMenu->addAction(m_deleteLayerAction);
    layerMenu->addAction(m_mergeDownAction);
    layerMenu->addAction(m_flattenAction);

    QMenu *imageMenu = m_compactMenu->addMenu(tr("Image"));
    imageMenu->addAction(m_placeImageAction);
    imageMenu->addAction(m_resizeAction);
    imageMenu->addAction(m_cropAction);
    imageMenu->addAction(m_rotateAction);
    imageMenu->addAction(m_flipHAction);
    imageMenu->addAction(m_flipVAction);

    QMenu *filtersMenu = m_compactMenu->addMenu(tr("Filters"));
    filtersMenu->addAction(m_blurAction);
    filtersMenu->addAction(m_sharpenAction);
    filtersMenu->addAction(m_brightnessAction);
    filtersMenu->addAction(m_contrastAction);
    filtersMenu->addAction(m_hueSatAction);

    QMenu *themeMenu = m_compactMenu->addMenu(tr("Theme"));
    themeMenu->addAction(m_darkThemeAction);
    themeMenu->addAction(m_lightThemeAction);
    themeMenu->addAction(m_systemThemeAction);

    m_compactMenu->addSeparator();
    m_compactMenu->addAction(m_preferencesAction);
    m_compactMenu->addAction(m_helpAction);
    m_compactMenu->addAction(m_aboutAction);

    m_titleMenuButton->setMenu(m_compactMenu);
}

void MainWindow::setupConnections()
{
    connect(m_canvas, &Canvas::modified, this, [this]() {
        m_isModified = true;
        updateTitle();
    });

    connect(m_commandHistory, &CommandHistory::canUndoChanged, this, &MainWindow::updateUndoRedoActions);
    connect(m_commandHistory, &CommandHistory::canRedoChanged, this, &MainWindow::updateUndoRedoActions);
    connect(m_commandHistory, &CommandHistory::commandExecuted, m_canvas, static_cast<void (QWidget::*)()>(&QWidget::update));

    connect(m_colorPicker, &ColorPicker::colorChanged, this, [this](const QColor &color) {
        m_canvas->setPrimaryColor(color);
        updateColorButton();
        m_toolOptionsWidget->refresh();
    });

    connect(m_canvas, &Canvas::colorPicked, this, [this](const QColor &color) {
        m_colorPicker->setColor(color);
        updateColorButton();
        m_toolOptionsWidget->refresh();
        statusBar()->showMessage(tr("Picked %1").arg(color.name().toUpper()), 1500);
    });

    connect(m_canvas, &Canvas::cursorPositionChanged, this, &MainWindow::updateStatusBar);
    connect(m_canvas, &Canvas::zoomChanged, this, &MainWindow::updateZoomDisplay);

    connect(m_canvas->getLayerManager(), &LayerManager::layersChanged, m_canvas, static_cast<void (QWidget::*)()>(&QWidget::update));
    connect(m_canvas->getLayerManager(), &LayerManager::currentLayerChanged, m_canvas, static_cast<void (QWidget::*)()>(&QWidget::update));

    connect(m_quickSizeSlider, &QSlider::valueChanged, this, [this](int value) {
        Tool *tool = m_canvas->getCurrentTool();
        if (!tool) {
            return;
        }
        tool->setSize(value);
        m_quickSizeLabel->setText(QString::number(value));
        m_toolOptionsWidget->refresh();
        m_canvas->update();
    });

    connect(m_quickOpacitySlider, &QSlider::valueChanged, this, [this](int value) {
        Tool *tool = m_canvas->getCurrentTool();
        if (!tool) {
            return;
        }
        tool->setOpacity(value / 100.0);
        m_quickOpacityLabel->setText(QStringLiteral("%1%").arg(value));
        m_toolOptionsWidget->refresh();
        m_canvas->update();
    });

    connect(m_canvasPanel, &CanvasPanel::backgroundChanged, this, [this](CanvasPanel::Background background) {
        if (background == CanvasPanel::Background::White) {
            setCanvasBackground(Canvas::WhiteBackground);
        } else if (background == CanvasPanel::Background::Black) {
            setCanvasBackground(Canvas::BlackBackground);
        } else {
            setCanvasBackground(Canvas::TransparentBackground);
        }
    });
    connect(m_canvasPanel, &CanvasPanel::gridToggled, this, [this](bool visible) {
        m_gridAction->setChecked(visible);
        toggleGrid();
    });
    connect(m_canvasPanel, &CanvasPanel::rulersToggled, this, [this](bool visible) {
        m_rulersAction->setChecked(visible);
        toggleRulers();
    });
    connect(m_canvasPanel, &CanvasPanel::resizeRequested, this, &MainWindow::resizeCanvas);

    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this, [this]() {
        IconLibrary::clearCache();
        refreshIcons();
        updateColorButton();
        updateTitle();
    });
}

void MainWindow::refreshIcons()
{
    for (const auto &entry : m_actionIcons) {
        entry.first->setIcon(IconLibrary::toolIcon(entry.second));
    }

    m_titleMenuButton->setIcon(IconLibrary::icon(QStringLiteral("menu")));
    m_panelsButton->setIcon(IconLibrary::icon(QStringLiteral("panel")));
    m_symmetryButton->setIcon(IconLibrary::icon(QStringLiteral("mirror")));
}

void MainWindow::updateColorButton()
{
    QColor color = m_canvas->getPrimaryColor();
    if (!color.isValid()) {
        color = Qt::black;
    }

    QPixmap pixmap(44, 44);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QColor ring = ThemeManager::instance()->isDark() ? QColor(255, 255, 255, 90) : QColor(0, 0, 0, 70);
    painter.setPen(QPen(ring, 2));
    painter.setBrush(color);
    painter.drawRoundedRect(QRectF(2, 2, 40, 40), 11, 11);
    painter.end();

    pixmap.setDevicePixelRatio(2.0);
    m_colorButton->setIcon(QIcon(pixmap));
}

void MainWindow::updateZoomDisplay()
{
    const QString text = QStringLiteral("%1%").arg(qRound(m_canvas->getZoomLevel() * 100));
    m_zoomValueButton->setText(text);

    if (m_statusZoom) {
        m_statusZoom->setText(text);
    }
}

void MainWindow::updateQuickControls()
{
    Tool *tool = m_canvas->getCurrentTool();
    const bool hasTool = tool != nullptr;

    m_quickSizeSlider->setEnabled(hasTool);
    m_quickOpacitySlider->setEnabled(hasTool);

    if (!hasTool) {
        return;
    }

    m_quickSizeSlider->blockSignals(true);
    m_quickOpacitySlider->blockSignals(true);
    m_quickSizeSlider->setValue(qBound(1, tool->getSize(), 300));
    m_quickOpacitySlider->setValue(qRound(tool->getOpacity() * 100));
    m_quickSizeSlider->blockSignals(false);
    m_quickOpacitySlider->blockSignals(false);

    m_quickSizeLabel->setText(QString::number(m_quickSizeSlider->value()));
    m_quickOpacityLabel->setText(QStringLiteral("%1%").arg(m_quickOpacitySlider->value()));
}

void MainWindow::applySymmetry(Canvas::SymmetryMode mode)
{
    m_canvas->setSymmetryMode(mode);
    updateSymmetryUi();
    statusBar()->showMessage(tr("Symmetry: %1").arg(m_symmetryGroup->checkedAction()->text()), 2000);
}

void MainWindow::updateSymmetryUi()
{
    const Canvas::SymmetryMode mode = m_canvas->symmetryMode();
    QAction *action = m_symmetryOffAction;
    if (mode == Canvas::SymmetryVertical) {
        action = m_symmetryVerticalAction;
    } else if (mode == Canvas::SymmetryHorizontal) {
        action = m_symmetryHorizontalAction;
    } else if (mode == Canvas::SymmetryBoth) {
        action = m_symmetryBothAction;
    }

    action->setChecked(true);
    m_symmetryButton->setToolTip(tr("Symmetry: %1").arg(action->text()));
}

void MainWindow::applyCompactMode(bool compact)
{
    if (!m_toolDock || !m_toolPalette) {
        return;
    }

    m_compactMode = compact;
    if (m_compactAction->isChecked() != compact) {
        m_compactAction->setChecked(compact);
    }

    statusBar()->setVisible(!compact);
    m_panelsButton->setVisible(!compact);

    m_menuBar->setVisible(!compact);
    m_titleMenuButton->setVisible(compact);
    m_fileGroupAction->setVisible(!compact);
    m_editGroupAction->setVisible(!compact);
    m_panelsButtonAction->setVisible(!compact);
    m_fileDivider->setVisible(!compact);
    m_editDivider->setVisible(!compact);

    m_titleBar->appLabel()->setVisible(!compact);
    m_titleBar->versionLabel()->setVisible(!compact);
    m_titleBar->brandDivider()->setVisible(!compact);

    m_canvas->setTouchMode(compact);

    if (compact) {
        addDockWidget(Qt::BottomDockWidgetArea, m_toolDock);
        m_toolDock->setMaximumWidth(QWIDGETSIZE_MAX);
        m_toolDock->setMinimumWidth(0);
        m_toolPalette->setButtonSize(46);
        m_toolPalette->setSeparatorsVisible(false);
        m_toolPalette->setColumns(qBound(4, width() / 48, 10));
        m_mainToolBar->setIconSize(QSize(22, 22));
        m_panelDock->hide();
        m_panelsButton->setChecked(false);
    } else {
        addDockWidget(Qt::LeftDockWidgetArea, m_toolDock);
        m_toolDock->setMinimumWidth(58);
        m_toolDock->setMaximumWidth(66);
        m_toolPalette->setButtonSize(40);
        m_toolPalette->setSeparatorsVisible(true);
        m_toolPalette->setColumns(1);
        m_mainToolBar->setIconSize(QSize(18, 18));
        m_panelDock->show();
        m_layerTab->setChecked(true);
        m_panelStack->setCurrentIndex(0);
        m_panelsButton->setChecked(true);
    }
}

void MainWindow::togglePanels()
{
    const bool visible = m_panelsButton->isChecked();
    if (m_panelsAction->isChecked() != visible) {
        m_panelsAction->blockSignals(true);
        m_panelsAction->setChecked(visible);
        m_panelsAction->blockSignals(false);
    }

    if (m_compactMode) {
        m_panelDock->setVisible(false);
        return;
    }

    auto *effect = new QGraphicsOpacityEffect(m_panelDock);
    m_panelDock->setGraphicsEffect(effect);

    auto *animation = new QPropertyAnimation(effect, "opacity", this);
    animation->setDuration(170);
    animation->setEasingCurve(QEasingCurve::OutCubic);

    if (visible) {
        m_panelDock->show();
        effect->setOpacity(0.0);
        animation->setStartValue(0.0);
        animation->setEndValue(1.0);
        connect(animation, &QPropertyAnimation::finished, this, [this, effect]() {
            if (m_panelDock->graphicsEffect() == effect) {
                m_panelDock->setGraphicsEffect(nullptr);
            }
        });
    } else {
        animation->setStartValue(1.0);
        animation->setEndValue(0.0);
        connect(animation, &QPropertyAnimation::finished, this, [this, effect]() {
            if (m_panelDock->graphicsEffect() == effect) {
                m_panelDock->hide();
                m_panelDock->setGraphicsEffect(nullptr);
            }
        });
    }

    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::toggleFullScreen()
{
    if (m_fullScreenAction->isChecked()) {
        showFullScreen();
    } else {
        showNormal();
    }
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);

    if (m_compactMode && m_toolPalette) {
        m_toolPalette->setColumns(qBound(4, width() / 48, 10));
    }
}

void MainWindow::newDocument()
{
    NewDocumentDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    m_canvas->newDocument(dialog.width(), dialog.height(), dialog.backgroundColor());
    m_currentFilePath.clear();
    m_isModified = false;
    m_statusSize->setText(QStringLiteral("%1 x %2").arg(dialog.width()).arg(dialog.height()));
    updateTitle();
}

void MainWindow::placeImage()
{
    const QString fileName = QFileDialog::getOpenFileName(this, tr("Place Image"), QString(), tr("Images (*.png *.jpg *.jpeg *.bmp *.gif *.webp);;All Files (*)"));
    if (fileName.isEmpty()) {
        return;
    }

    QImageReader reader(fileName);
    reader.setAutoTransform(true);
    const QImage image = reader.read();
    if (image.isNull()) {
        statusBar()->showMessage(tr("Could not load %1").arg(QFileInfo(fileName).fileName()), 3000);
        return;
    }

    if (m_canvas->placeImage(image)) {
        m_isModified = true;
        updateCanvasPanel();
        updateTitle();
        statusBar()->showMessage(tr("Placed %1 as a new layer").arg(QFileInfo(fileName).fileName()), 2500);
    }
}

void MainWindow::openDocument()
{
    const QString fileName = QFileDialog::getOpenFileName(this, tr("Open Document"), QString(), tr("Images (*.png *.jpg *.jpeg *.bmp *.gif);;All Files (*)"));
    if (fileName.isEmpty()) {
        return;
    }

    if (m_canvas->loadDocument(fileName)) {
        m_currentFilePath = fileName;
        m_isModified = false;
        const QSize size = m_canvas->getDocumentSize();
        m_statusSize->setText(QStringLiteral("%1 x %2").arg(size.width()).arg(size.height()));
        updateTitle();
        updateZoomDisplay();
    }
}

void MainWindow::saveDocument()
{
    if (m_currentFilePath.isEmpty()) {
        saveDocumentAs();
        return;
    }

    if (m_canvas->saveDocument(m_currentFilePath)) {
        m_isModified = false;
        updateTitle();
        statusBar()->showMessage(tr("Saved %1").arg(QFileInfo(m_currentFilePath).fileName()), 2000);
    } else {
        QMessageBox::warning(this, tr("Save"), tr("Could not save the image."));
    }
}

void MainWindow::saveDocumentAs()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("Save Document"), QString(), tr("PNG Image (*.png);;JPEG Image (*.jpg);;BMP Image (*.bmp)"));
    if (fileName.isEmpty()) {
        return;
    }

    if (QFileInfo(fileName).suffix().isEmpty()) {
        fileName.append(QStringLiteral(".png"));
    }

    if (m_canvas->saveDocument(fileName)) {
        m_currentFilePath = fileName;
        m_isModified = false;
        updateTitle();
        statusBar()->showMessage(tr("Saved %1").arg(QFileInfo(fileName).fileName()), 2000);
    } else {
        QMessageBox::warning(this, tr("Save"), tr("Could not save the image."));
    }
}

void MainWindow::exportImage()
{
    saveDocumentAs();
}

void MainWindow::print()
{
    QPrinter printer(QPrinter::HighResolution);
    QPrintDialog dialog(&printer, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QImage image = m_canvas->getCompositeImage();
    if (image.isNull()) {
        return;
    }

    QPainter painter(&printer);
    const QRect targetRect = painter.viewport();
    QSize scaledSize = image.size();
    scaledSize.scale(targetRect.size(), Qt::KeepAspectRatio);
    painter.setViewport(targetRect.x(), targetRect.y(), scaledSize.width(), scaledSize.height());
    painter.setWindow(image.rect());
    painter.drawImage(0, 0, image);
}

void MainWindow::undo()
{
    m_commandHistory->undo();
}

void MainWindow::redo()
{
    m_commandHistory->redo();
}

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
        statusBar()->showMessage(tr("Pasted image as a new layer"), 2000);
    }
}

void MainWindow::selectAll()
{
    m_canvas->selectAllMarquee();
    statusBar()->showMessage(tr("Whole canvas selected"), 1500);
}

void MainWindow::deselectAll()
{
    m_canvas->clearMarqueeSelection();
    m_canvas->clearSelection();
}

void MainWindow::invertSelection()
{
    m_canvas->invertMarqueeSelection();
    statusBar()->showMessage(tr("Selection inverted"), 1500);
}

void MainWindow::clearLayer()
{
    if (m_canvas->clearCurrentLayer()) {
        statusBar()->showMessage(tr("Layer cleared"), 1500);
    }
}

void MainWindow::zoomIn()
{
    m_canvas->zoomIn();
}

void MainWindow::zoomOut()
{
    m_canvas->zoomOut();
}

void MainWindow::zoomFit()
{
    m_canvas->zoomToFit();
}

void MainWindow::zoomActual()
{
    m_canvas->zoomToActual();
}

void MainWindow::toggleGrid()
{
    m_canvas->setGridVisible(m_gridAction->isChecked());
}

void MainWindow::toggleRulers()
{
    m_canvas->setRulersVisible(m_rulersAction->isChecked());
}

void MainWindow::resizeCanvas()
{
    CanvasSizeDialog dialog(m_canvas->getDocumentSize(), this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QSize newSize = dialog.canvasSize();
    if (!m_canvas->resizeDocument(newSize)) {
        return;
    }

    m_isModified = true;
    m_statusSize->setText(QStringLiteral("%1 x %2").arg(newSize.width()).arg(newSize.height()));
    updateCanvasPanel();
    updateTitle();
    statusBar()->showMessage(tr("Canvas resized to %1 x %2").arg(newSize.width()).arg(newSize.height()), 2500);
}

void MainWindow::cropCanvas()
{
    const QImage image = m_canvas->getCompositeImage();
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

    if (bounds.size() == m_canvas->getDocumentSize()) {
        statusBar()->showMessage(tr("Canvas already fits the visible content"), 2000);
        return;
    }

    if (m_canvas->cropDocument(bounds)) {
        m_isModified = true;
        const QSize size = m_canvas->getDocumentSize();
        m_statusSize->setText(QStringLiteral("%1 x %2").arg(size.width()).arg(size.height()));
        updateTitle();
        statusBar()->showMessage(tr("Canvas cropped to visible content"), 2500);
    }
}

void MainWindow::rotateImage()
{
    if (m_canvas->rotateDocument90(true)) {
        m_isModified = true;
        const QSize size = m_canvas->getDocumentSize();
        m_statusSize->setText(QStringLiteral("%1 x %2").arg(size.width()).arg(size.height()));
        updateTitle();
    }
}

void MainWindow::flipHorizontal()
{
    if (m_canvas->flipDocument(true, false)) {
        m_isModified = true;
        updateTitle();
    }
}

void MainWindow::flipVertical()
{
    if (m_canvas->flipDocument(false, true)) {
        m_isModified = true;
        updateTitle();
    }
}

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
    }
}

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

void MainWindow::openShortcutsEditor()
{
    QList<QPair<QString, QList<QKeySequence>>> items;
    for (const auto &entry : m_shortcutActions) {
        QString label = entry.second->text();
        label.remove(QLatin1Char('&'));
        items.append(qMakePair(label, entry.second->shortcuts()));
    }

    ShortcutsDialog dialog(items, m_defaultShortcuts, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QList<QList<QKeySequence>> sequences = dialog.keySequences();
    for (int i = 0; i < m_shortcutActions.size() && i < sequences.size(); ++i) {
        m_shortcutActions.at(i).second->setShortcuts(sequences.at(i));
    }
    saveShortcutOverrides();
    statusBar()->showMessage(tr("Keyboard shortcuts updated"), 2000);
}

void MainWindow::registerShortcutActions()
{
    const auto add = [this](const QString &id, QAction *action) {
        if (action) {
            m_shortcutActions.append(qMakePair(id, action));
        }
    };

    add(QStringLiteral("file.new"), m_newAction);
    add(QStringLiteral("file.open"), m_openAction);
    add(QStringLiteral("file.placeImage"), m_placeImageAction);
    add(QStringLiteral("file.save"), m_saveAction);
    add(QStringLiteral("file.saveAs"), m_saveAsAction);
    add(QStringLiteral("file.export"), m_exportAction);
    add(QStringLiteral("file.print"), m_printAction);
    add(QStringLiteral("file.exit"), m_exitAction);

    add(QStringLiteral("edit.undo"), m_undoAction);
    add(QStringLiteral("edit.redo"), m_redoAction);
    add(QStringLiteral("edit.cut"), m_cutAction);
    add(QStringLiteral("edit.copy"), m_copyAction);
    add(QStringLiteral("edit.paste"), m_pasteAction);
    add(QStringLiteral("edit.clearLayer"), m_clearLayerAction);
    add(QStringLiteral("edit.selectAll"), m_selectAllAction);
    add(QStringLiteral("edit.deselect"), m_deselectAction);
    add(QStringLiteral("edit.invertSelection"), m_invertSelectionAction);

    add(QStringLiteral("view.zoomIn"), m_zoomInAction);
    add(QStringLiteral("view.zoomOut"), m_zoomOutAction);
    add(QStringLiteral("view.zoomFit"), m_zoomFitAction);
    add(QStringLiteral("view.zoomActual"), m_zoomActualAction);
    add(QStringLiteral("view.grid"), m_gridAction);
    add(QStringLiteral("view.rulers"), m_rulersAction);
    add(QStringLiteral("view.fullScreen"), m_fullScreenAction);
    add(QStringLiteral("view.panels"), m_panelsAction);
    add(QStringLiteral("view.compact"), m_compactAction);

    add(QStringLiteral("tool.brush"), m_brushAction);
    add(QStringLiteral("tool.pen"), m_penAction);
    add(QStringLiteral("tool.pencil"), m_pencilAction);
    add(QStringLiteral("tool.eraser"), m_eraserAction);
    add(QStringLiteral("tool.spray"), m_sprayAction);
    add(QStringLiteral("tool.calligraphy"), m_calligraphyAction);
    add(QStringLiteral("tool.line"), m_lineAction);
    add(QStringLiteral("tool.rectangle"), m_rectAction);
    add(QStringLiteral("tool.ellipse"), m_ellipseAction);
    add(QStringLiteral("tool.polygon"), m_polygonAction);
    add(QStringLiteral("tool.fill"), m_fillAction);
    add(QStringLiteral("tool.eyedropper"), m_eyedropperAction);
    add(QStringLiteral("tool.text"), m_textAction);
    add(QStringLiteral("tool.marquee"), m_marqueeAction);
    add(QStringLiteral("tool.select"), m_selectAction);

    add(QStringLiteral("layer.new"), m_newLayerAction);
    add(QStringLiteral("layer.duplicate"), m_duplicateLayerAction);
    add(QStringLiteral("layer.delete"), m_deleteLayerAction);
    add(QStringLiteral("layer.mergeDown"), m_mergeDownAction);
    add(QStringLiteral("layer.flatten"), m_flattenAction);

    add(QStringLiteral("image.resize"), m_resizeAction);
    add(QStringLiteral("image.crop"), m_cropAction);
    add(QStringLiteral("image.rotate"), m_rotateAction);
    add(QStringLiteral("image.flipH"), m_flipHAction);
    add(QStringLiteral("image.flipV"), m_flipVAction);

    add(QStringLiteral("help.shortcuts"), m_helpAction);
}

void MainWindow::loadShortcutOverrides()
{
    m_defaultShortcuts.clear();
    QSettings settings;
    const int shortcutsFormat = settings.value(QStringLiteral("shortcuts/format"), 1).toInt();

    for (const auto &entry : m_shortcutActions) {
        m_defaultShortcuts.append(entry.second->shortcuts());
        const QString key = QStringLiteral("shortcuts/") + entry.first;
        if (settings.contains(key)) {
            const QVariant storedValue = settings.value(key);
            const bool storedIsList = storedValue.typeId() == QMetaType::QStringList;
            QStringList stored;
            if (storedIsList) {
                stored = storedValue.toStringList();
            } else if (!storedValue.toString().isEmpty()) {
                stored.append(storedValue.toString());
            }

            QList<QKeySequence> sequences;
            for (const QString &value : stored) {
                if (!value.isEmpty()) {
                    sequences.append(QKeySequence(value));
                }
            }
            if (shortcutsFormat < 2 && !storedIsList && sequences.size() == 1) {
                // Legacy saves predate the alternate column; keep the built-in alternate when the primary is unchanged.
                const QList<QKeySequence> defaultSequences = m_defaultShortcuts.last();
                if (!defaultSequences.isEmpty() && sequences.first() == defaultSequences.first()) {
                    for (int index = 1; index < defaultSequences.size(); ++index) {
                        sequences.append(defaultSequences.at(index));
                    }
                }
            }
            entry.second->setShortcuts(sequences);
        }
    }
}

void MainWindow::saveShortcutOverrides()
{
    QSettings settings;
    settings.setValue(QStringLiteral("shortcuts/format"), 2);
    for (const auto &entry : m_shortcutActions) {
        QStringList values;
        for (const QKeySequence &sequence : entry.second->shortcuts()) {
            values.append(sequence.toString(QKeySequence::PortableText));
        }
        settings.setValue(QStringLiteral("shortcuts/") + entry.first, values);
    }
}

void MainWindow::showHelp()
{
    openShortcutsEditor();
}

void MainWindow::selectTool()
{
    QAction *action = qobject_cast<QAction *>(sender());
    if (!action) {
        action = m_toolActionGroup->checkedAction();
    }
    if (!action) {
        return;
    }

    Tool *tool = nullptr;
    if (action == m_brushAction) {
        tool = new BrushTool(m_canvas);
    } else if (action == m_penAction) {
        tool = new PenTool(m_canvas);
    } else if (action == m_pencilAction) {
        tool = new PencilTool(m_canvas);
    } else if (action == m_eraserAction) {
        tool = new EraserTool(m_canvas);
    } else if (action == m_lineAction) {
        tool = new LineTool(m_canvas);
    } else if (action == m_rectAction) {
        tool = new RectangleTool(m_canvas);
    } else if (action == m_ellipseAction) {
        tool = new EllipseTool(m_canvas);
    } else if (action == m_polygonAction) {
        tool = new PolygonTool(m_canvas);
    } else if (action == m_marqueeAction) {
        tool = new MarqueeTool(m_canvas);
    } else if (action == m_selectAction) {
        tool = new SelectTool(m_canvas);
    } else if (action == m_textAction) {
        tool = new TextTool(m_canvas);
    } else if (action == m_fillAction) {
        tool = new FillTool(m_canvas);
    } else if (action == m_sprayAction) {
        tool = new SprayTool(m_canvas);
    } else if (action == m_calligraphyAction) {
        tool = new CalligraphyTool(m_canvas);
    } else if (action == m_eyedropperAction) {
        tool = new EyedropperTool(m_canvas);
    }

    if (!tool) {
        return;
    }

    m_toolOptionsWidget->setTool(tool);
    m_canvas->setCurrentTool(tool);
    connect(tool, &Tool::propertyChanged, this, &MainWindow::updateQuickControls);

    updateQuickControls();
    statusBar()->showMessage(tr("%1 tool").arg(tool->getName()), 1200);
}

void MainWindow::updateTitle()
{
    QString documentTitle = m_currentFilePath.isEmpty() ? tr("Untitled") : QFileInfo(m_currentFilePath).fileName();
    QString windowTitle = documentTitle + QStringLiteral(" - ") + tr("Drawing App");

    if (m_isModified) {
        windowTitle.prepend(QStringLiteral("* "));
        documentTitle += QStringLiteral(" •");
    }

    setWindowTitle(windowTitle);

    if (m_titleBar) {
        m_titleBar->titleLabel()->setText(documentTitle);
    }
}

void MainWindow::updateStatusBar()
{
    const QPoint pos = m_canvas->getCursorPosition();
    if (m_statusPosition) {
        m_statusPosition->setText(QStringLiteral("x %1  y %2").arg(pos.x()).arg(pos.y()));
    }
}

void MainWindow::updateUndoRedoActions()
{
    m_undoAction->setEnabled(m_commandHistory->canUndo());
    m_redoAction->setEnabled(m_commandHistory->canRedo());
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_isModified) {
        const QMessageBox::StandardButton reply = QMessageBox::question(this,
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
    if (event->key() == Qt::Key_BracketLeft || event->key() == Qt::Key_BracketRight) {
        Tool *tool = m_canvas->getCurrentTool();
        if (tool) {
            const int delta = event->key() == Qt::Key_BracketRight ? 5 : -5;
            tool->setSize(qBound(1, tool->getSize() + delta, 1000));
            m_toolOptionsWidget->refresh();
            updateQuickControls();
            m_canvas->update();
            statusBar()->showMessage(tr("Brush size: %1").arg(tool->getSize()), 900);
        }
        event->accept();
        return;
    }

    QMainWindow::keyPressEvent(event);
}

void MainWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);

    if (event->type() == QEvent::WindowStateChange && m_titleBar) {
        m_titleBar->setMaximized(isMaximized());
    }
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);

#ifdef Q_OS_WIN
    if (!m_nativeFrameReady) {
        m_nativeFrameReady = true;

        const HWND handle = reinterpret_cast<HWND>(winId());
        const LONG_PTR style = GetWindowLongPtr(handle, GWL_STYLE);
        SetWindowLongPtr(handle, GWL_STYLE, style | WS_THICKFRAME | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
        SetWindowPos(handle, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
#endif
    if (!m_windowFadeDone) {
        m_windowFadeDone = true;
        setWindowOpacity(0.0);

        auto *animation = new QPropertyAnimation(this, "windowOpacity", this);
        animation->setDuration(190);
        animation->setStartValue(0.0);
        animation->setEndValue(1.0);
        animation->setEasingCurve(QEasingCurve::OutCubic);
        animation->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

bool MainWindow::nativeEvent(const QByteArray &eventType, void *message, qintptr *result)
{
#ifdef Q_OS_WIN
    if (eventType == QByteArrayLiteral("windows_generic_MSG") && message) {
        MSG *msg = static_cast<MSG *>(message);

        if (msg->message == WM_NCCALCSIZE && msg->wParam == TRUE) {
            auto *params = reinterpret_cast<NCCALCSIZE_PARAMS *>(msg->lParam);
            if (isMaximized()) {
                MONITORINFO info;
                info.cbSize = sizeof(MONITORINFO);
                if (GetMonitorInfoW(MonitorFromWindow(msg->hwnd, MONITOR_DEFAULTTONEAREST), &info)) {
                    params->rgrc[0] = info.rcWork;
                }
            }
            *result = 0;
            return true;
        }

        if (msg->message == WM_NCHITTEST && !isMaximized() && !isFullScreen()) {
            constexpr int border = 6;
            const QPoint position(GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam));
            const QRect frame = frameGeometry();

            const bool left = position.x() >= frame.left() && position.x() < frame.left() + border;
            const bool right = position.x() <= frame.right() && position.x() > frame.right() - border;
            const bool top = position.y() >= frame.top() && position.y() < frame.top() + border;
            const bool bottom = position.y() <= frame.bottom() && position.y() > frame.bottom() - border;

            if (left && top) {
                *result = HTTOPLEFT;
                return true;
            }
            if (right && top) {
                *result = HTTOPRIGHT;
                return true;
            }
            if (left && bottom) {
                *result = HTBOTTOMLEFT;
                return true;
            }
            if (right && bottom) {
                *result = HTBOTTOMRIGHT;
                return true;
            }
            if (left) {
                *result = HTLEFT;
                return true;
            }
            if (right) {
                *result = HTRIGHT;
                return true;
            }
            if (top) {
                *result = HTTOP;
                return true;
            }
            if (bottom) {
                *result = HTBOTTOM;
                return true;
            }
        }
    }
#endif

    return QMainWindow::nativeEvent(eventType, message, result);
}

void MainWindow::setCanvasBackground(Canvas::BackgroundMode mode)
{
    m_canvas->setBackgroundMode(mode);

    if (m_canvasPanel) {
        if (mode == Canvas::WhiteBackground) {
            m_canvasPanel->setBackground(CanvasPanel::Background::White);
        } else if (mode == Canvas::BlackBackground) {
            m_canvasPanel->setBackground(CanvasPanel::Background::Black);
        } else {
            m_canvasPanel->setBackground(CanvasPanel::Background::Transparent);
        }
    }

    if (m_backgroundTransparentAction) {
        m_backgroundTransparentAction->setChecked(mode == Canvas::TransparentBackground);
        m_backgroundWhiteAction->setChecked(mode == Canvas::WhiteBackground);
        m_backgroundBlackAction->setChecked(mode == Canvas::BlackBackground);
    }
}

void MainWindow::updateCanvasPanel()
{
    if (!m_canvasPanel) {
        return;
    }

    m_canvasPanel->setCanvasSize(m_canvas->getDocumentSize());
    m_canvasPanel->setGridVisible(m_canvas->isGridVisible());
    m_canvasPanel->setRulersVisible(m_canvas->areRulersVisible());
}

void MainWindow::showPanelPage(int index)
{
    if (!m_panelStack || m_panelStack->currentIndex() == index) {
        return;
    }

    m_panelStack->setCurrentIndex(index);
    if (index == 3) {
        updateCanvasPanel();
    }

    auto *effect = new QGraphicsOpacityEffect(m_panelStack);
    m_panelStack->setGraphicsEffect(effect);
    effect->setOpacity(0.15);

    auto *animation = new QPropertyAnimation(effect, "opacity", this);
    animation->setDuration(160);
    animation->setStartValue(0.15);
    animation->setEndValue(1.0);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(animation, &QPropertyAnimation::finished, this, [this, effect]() {
        if (m_panelStack->graphicsEffect() == effect) {
            m_panelStack->setGraphicsEffect(nullptr);
        }
    });
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::loadSettings()
{
    QSettings settings(QStringLiteral("DrawingApp"), QStringLiteral("DrawingApp"));
    restoreGeometry(settings.value(QStringLiteral("ui/geometry_v2")).toByteArray());
    restoreState(settings.value(QStringLiteral("ui/windowState_v2")).toByteArray());

    const int themeValue = settings.value(QStringLiteral("ui/theme"), static_cast<int>(ThemeManager::DarkTheme)).toInt();
    ThemeManager::Theme theme = ThemeManager::DarkTheme;
    if (themeValue == ThemeManager::LightTheme) {
        theme = ThemeManager::LightTheme;
    } else if (themeValue == ThemeManager::SystemTheme) {
        theme = ThemeManager::SystemTheme;
    }
    ThemeManager::instance()->setTheme(theme);
    m_darkThemeAction->setChecked(theme == ThemeManager::DarkTheme);
    m_lightThemeAction->setChecked(theme == ThemeManager::LightTheme);
    m_systemThemeAction->setChecked(theme == ThemeManager::SystemTheme);

    bool compact = settings.value(QStringLiteral("ui/compactMode"), false).toBool();
    if (!settings.contains(QStringLiteral("ui/compactMode"))) {
        const QScreen *screen = QGuiApplication::primaryScreen();
        compact = screen && screen->availableGeometry().width() < 1100;
    }

    const int backgroundValue = settings.value(QStringLiteral("ui/canvasBackground"), static_cast<int>(Canvas::TransparentBackground)).toInt();
    Canvas::BackgroundMode background = Canvas::TransparentBackground;
    if (backgroundValue == Canvas::WhiteBackground) {
        background = Canvas::WhiteBackground;
    } else if (backgroundValue == Canvas::BlackBackground) {
        background = Canvas::BlackBackground;
    }
    setCanvasBackground(background);
    updateCanvasPanel();

    const QSize size = m_canvas->getDocumentSize();
    m_statusSize->setText(QStringLiteral("%1 x %2").arg(size.width()).arg(size.height()));
    updateZoomDisplay();

    applyCompactMode(compact);
}

void MainWindow::saveSettings()
{
    QSettings settings(QStringLiteral("DrawingApp"), QStringLiteral("DrawingApp"));
    settings.setValue(QStringLiteral("ui/geometry_v2"), saveGeometry());
    settings.setValue(QStringLiteral("ui/windowState_v2"), saveState());
    settings.setValue(QStringLiteral("ui/compactMode"), m_compactMode);
    settings.setValue(QStringLiteral("ui/theme"), static_cast<int>(ThemeManager::instance()->currentTheme()));
    settings.setValue(QStringLiteral("ui/canvasBackground"), static_cast<int>(m_canvas->backgroundMode()));
}
