#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "canvas.h"

#include <QActionGroup>
#include <QList>
#include <QMainWindow>
#include <QPair>

class CanvasPanel;
class ColorPicker;
class CommandHistory;
class LayerWidget;
class QDockWidget;
class QFrame;
class QLabel;
class QMenu;
class QMenuBar;
class QSlider;
class QStackedWidget;
class QToolBar;
class QToolButton;
class Tool;
class TitleBar;
class ToolOptionsWidget;
class ToolPalette;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;

private slots:
    void newDocument();
    void openDocument();
    void saveDocument();
    void saveDocumentAs();
    void exportImage();
    void print();

    void undo();
    void redo();
    void cut();
    void copy();
    void paste();
    void selectAll();
    void deselectAll();
    void invertSelection();
    void placeImage();
    void clearLayer();

    void zoomIn();
    void zoomOut();
    void zoomFit();
    void zoomActual();
    void toggleGrid();
    void toggleRulers();
    void toggleFullScreen();
    void togglePanels();
    void applyCompactMode(bool compact);

    void resizeCanvas();
    void cropCanvas();
    void rotateImage();
    void flipHorizontal();
    void flipVertical();

    void newLayer();
    void duplicateLayer();
    void deleteLayer();
    void mergeDown();
    void flattenImage();

    void applyBlur();
    void applySharpen();
    void adjustBrightness();
    void adjustContrast();
    void adjustHueSaturation();

    void showPreferences();
    void showAbout();
    void showHelp();

    void selectTool();
    void updateTitle();
    void updateStatusBar();
    void updateUndoRedoActions();
    void updateQuickControls();
    void updateColorButton();
    void updateZoomDisplay();
    void refreshIcons();

private:
    void createActions();
    void createMenus();
    void createTitleBar();
    void createToolBars();
    void createToolRail();
    void createDockWidgets();
    void createStatusBar();
    void createCompactMenu();
    void setupConnections();
    void loadSettings();
    void saveSettings();
    QAction *createAction(const QString &text, const QString &iconName, const QKeySequence &shortcut = QKeySequence());
    void applySymmetry(Canvas::SymmetryMode mode);
    void setCanvasBackground(Canvas::BackgroundMode mode);
    void updateCanvasPanel();
    void showPanelPage(int index);
    void updateSymmetryUi();

    Canvas *m_canvas;

    QDockWidget *m_toolDock;
    QDockWidget *m_panelDock;
    QStackedWidget *m_panelStack;
    QToolButton *m_layerTab;
    QToolButton *m_colorTab;
    QToolButton *m_optionsTab;
    QToolButton *m_canvasTab;

    ToolPalette *m_toolPalette;
    LayerWidget *m_layerWidget;
    ColorPicker *m_colorPicker;
    ToolOptionsWidget *m_toolOptionsWidget;
    CanvasPanel *m_canvasPanel;

    QToolBar *m_mainToolBar;
    TitleBar *m_titleBar;
    QMenuBar *m_menuBar;
    QToolButton *m_titleMenuButton;
    QFrame *m_fileGroup;
    QWidget *m_editGroup;
    QWidget *m_brushGroup;
    QAction *m_fileDivider;
    QAction *m_editDivider;
    QAction *m_brushDivider;
    QAction *m_fileGroupAction;
    QAction *m_editGroupAction;
    QAction *m_panelsButtonAction;
    QToolButton *m_colorButton;
    QToolButton *m_symmetryButton;
    QToolButton *m_panelsButton;
    QToolButton *m_zoomValueButton;
    QSlider *m_quickSizeSlider;
    QSlider *m_quickOpacitySlider;
    QLabel *m_quickSizeLabel;
    QLabel *m_quickOpacityLabel;
    QLabel *m_statusPosition;
    QLabel *m_statusSize;
    QLabel *m_statusZoom;

    QMenu *m_compactMenu;
    CommandHistory *m_commandHistory;

    QAction *m_newAction;
    QAction *m_openAction;
    QAction *m_saveAction;
    QAction *m_saveAsAction;
    QAction *m_exportAction;
    QAction *m_printAction;
    QAction *m_exitAction;

    QAction *m_undoAction;
    QAction *m_redoAction;
    QAction *m_cutAction;
    QAction *m_copyAction;
    QAction *m_pasteAction;
    QAction *m_selectAllAction;
    QAction *m_invertSelectionAction;
    QAction *m_placeImageAction;
    QAction *m_deselectAction;
    QAction *m_clearLayerAction;

    QAction *m_zoomInAction;
    QAction *m_zoomOutAction;
    QAction *m_zoomFitAction;
    QAction *m_zoomActualAction;
    QAction *m_gridAction;
    QAction *m_rulersAction;
    QAction *m_fullScreenAction;
    QAction *m_panelsAction;
    QAction *m_compactAction;

    QAction *m_resizeAction;
    QAction *m_cropAction;
    QAction *m_rotateAction;
    QAction *m_flipHAction;
    QAction *m_flipVAction;

    QAction *m_newLayerAction;
    QAction *m_duplicateLayerAction;
    QAction *m_deleteLayerAction;
    QAction *m_mergeDownAction;
    QAction *m_flattenAction;

    QActionGroup *m_toolActionGroup;
    QAction *m_brushAction;
    QAction *m_penAction;
    QAction *m_pencilAction;
    QAction *m_eraserAction;
    QAction *m_lineAction;
    QAction *m_rectAction;
    QAction *m_ellipseAction;
    QAction *m_polygonAction;
    QAction *m_marqueeAction;
    QAction *m_selectAction;
    QAction *m_textAction;
    QAction *m_fillAction;
    QAction *m_sprayAction;
    QAction *m_calligraphyAction;
    QAction *m_eyedropperAction;

    QActionGroup *m_symmetryGroup;
    QAction *m_symmetryOffAction;
    QAction *m_symmetryVerticalAction;
    QAction *m_symmetryHorizontalAction;
    QAction *m_symmetryBothAction;

    QAction *m_blurAction;
    QAction *m_sharpenAction;
    QAction *m_brightnessAction;
    QAction *m_contrastAction;
    QAction *m_hueSatAction;

    QAction *m_preferencesAction;
    QAction *m_darkThemeAction;
    QAction *m_lightThemeAction;
    QAction *m_systemThemeAction;
    QActionGroup *m_backgroundGroup;
    QAction *m_backgroundTransparentAction;
    QAction *m_backgroundWhiteAction;
    QAction *m_backgroundBlackAction;

    QAction *m_aboutAction;
    QAction *m_helpAction;

    QVector<QPair<QString, QAction *>> m_shortcutActions;
    QList<QList<QKeySequence>> m_defaultShortcuts;
    void registerShortcutActions();
    void loadShortcutOverrides();
    void saveShortcutOverrides();
    void openShortcutsEditor();

    QList<QPair<QAction *, QString>> m_actionIcons;
    QString m_currentFilePath;
    bool m_isModified;
    bool m_compactMode;
    bool m_nativeFrameReady;
    bool m_windowFadeDone;
};

#endif
