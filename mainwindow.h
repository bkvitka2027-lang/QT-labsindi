#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QMap>
#include <QTextEdit>
#include <QMouseEvent>

class QLineEdit;
class QLabel;
class QWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private slots:
    void startApp();
    void closeApp();
    void updateActiveWindow();

private:
    QString executeCommand(const QString &cmd);
    void setVolume(int percent);
    void cleanTemp();
    void cleanRecycle();
    void killProcess(const QString &name);
    void showStatistics();
    QString formatTime(int seconds);
    void showHelpPanel(QWidget *parent);
    void hideHelpPanel(QWidget *parent);

    QWidget *compactWidget;
    QTextEdit *outputArea;
    QTextEdit *helpPanel;
    QTimer *activityTimer;
    QMap<QString, int> windowTime;
    QString lastWindow;
    int totalSeconds;
    bool helpExpanded;
    int normalHeight;
    int expandedHeight;
    QRect originalGeometry;
    bool dragging;
    QPoint dragPos;
};

#endif
