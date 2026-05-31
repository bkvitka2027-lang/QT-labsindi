#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLineEdit>
#include <QTextEdit>
#include <QLabel>
#include <QMessageBox>
#include <QApplication>
#include <QScreen>
#include <QMouseEvent>
#include <QDir>
#include <windows.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <shellapi.h>

#pragma comment(lib, "ole32.lib")

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), totalSeconds(0), helpExpanded(false), dragging(false)
{
    setWindowTitle("WorkWatch");
    setFixedSize(550, 550);
    setWindowFlags(Qt::FramelessWindowHint);

    QScreen *screen = QApplication::primaryScreen();
    if (screen) {
        QRect geo = screen->geometry();
        move(geo.width()/2 - width()/2, geo.height()/2 - height()/2);
    }

    QWidget *central = new QWidget(this);
    central->setStyleSheet(
        "background-color: #0a0f0a;"
        "border-radius: 20px;"
        "border: 1px solid #2a5a2a;"
        );

    QVBoxLayout *layout = new QVBoxLayout(central);
    layout->setContentsMargins(30, 30, 30, 30);
    layout->setSpacing(20);

    QLabel *titleLabel = new QLabel("WORKWATCH");
    titleLabel->setStyleSheet(
        "font-size: 32px; font-weight: bold; color: #2a9e2a;"
        "letter-spacing: 4px;"
        );
    titleLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(titleLabel);

    QLabel *subtitle = new QLabel("Система керування робочим часом");
    subtitle->setStyleSheet("font-size: 13px; color: #6a9e6a;");
    subtitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(subtitle);

    layout->addSpacing(15);

    QLabel *instructionTitle = new QLabel("ІНСТРУКЦІЯ");
    instructionTitle->setStyleSheet("font-size: 16px; font-weight: bold; color: #2a9e2a;");
    layout->addWidget(instructionTitle);

    QTextEdit *instructions = new QTextEdit;
    instructions->setReadOnly(true);
    instructions->setStyleSheet(
        "background-color: #0a1a0a; border-radius: 12px;"
        "padding: 15px; font-size: 12px; color: #8ade8a;"
        "border: 1px solid #2a5a2a;"
        );
    instructions->setPlainText(
        "  Після натискання кнопки СТАРТ з'явиться маленьке плаваюче вікно\n"
        "  Ви можете ПЕРЕТЯГУВАТИ його мишею в будь-який кут екрану\n"
        "  Введіть команду в текстове поле і натисніть Enter\n"
        "  Щоб закрити програму — натисніть X на вкладці\n\n"
        "  ОСНОВНІ КОМАНДИ:\n"
        "    /sound 0-100    - змiнити гучнiсть\n"
        "    /clean          - очистити смiття\n"
        "    /clean recycle  - очистити кошик\n"
        "    /kill NAME      - закрити програму\n"
        "    /help           - показати всi команди\n\n"
        "  ПРИКЛАДИ:\n"
        "    /sound 50\n"
        "    /clean\n"
        "    /kill notepad"
        );
    layout->addWidget(instructions);

    layout->addSpacing(15);

    QPushButton *startBtn = new QPushButton("СТАРТ");
    startBtn->setStyleSheet(
        "background-color: #1a3a1a; border-radius: 25px; padding: 12px;"
        "font-size: 14px; font-weight: bold; color: #2a9e2a;"
        "border: 1px solid #2a9e2a;"
        );
    startBtn->setCursor(Qt::PointingHandCursor);
    connect(startBtn, &QPushButton::clicked, this, &MainWindow::startApp);
    layout->addWidget(startBtn);

    setCentralWidget(central);
}

MainWindow::~MainWindow() {}

void MainWindow::startApp()
{
    compactWidget = new QWidget;
    compactWidget->setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    compactWidget->setAttribute(Qt::WA_TranslucentBackground);
    compactWidget->setFixedSize(340, 150);
    compactWidget->setStyleSheet(
        "background-color: #0a0f0a;"
        "border-radius: 14px;"
        "border: 1px solid #2a5a2a;"
        );

    QVBoxLayout *layout = new QVBoxLayout(compactWidget);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(8);

    QHBoxLayout *titleBar = new QHBoxLayout;
    QLabel *title = new QLabel("WORKWATCH");
    title->setStyleSheet("color: #2a9e2a; font-weight: bold; font-size: 12px; letter-spacing: 2px;");
    titleBar->addWidget(title);

    titleBar->addStretch();

    QPushButton *closeBtn = new QPushButton("X");
    closeBtn->setFixedSize(24, 24);
    closeBtn->setStyleSheet(
        "background-color: #1a3a1a; border-radius: 12px;"
        "color: #2a9e2a; font-weight: bold; border: 1px solid #2a5a2a;"
        );
    connect(closeBtn, &QPushButton::clicked, this, &MainWindow::closeApp);
    titleBar->addWidget(closeBtn);
    layout->addLayout(titleBar);

    QLineEdit *compactInput = new QLineEdit;
    compactInput->setPlaceholderText(" введiть команду...");
    compactInput->setMinimumHeight(38);
    compactInput->setStyleSheet(
        "background-color: #0a1a0a; border-radius: 20px; padding: 10px 15px;"
        "color: #8ade8a; font-size: 12px; border: 1px solid #2a5a2a;"
        );
    layout->addWidget(compactInput);

    outputArea = new QTextEdit;
    outputArea->setReadOnly(true);
    outputArea->setMaximumHeight(55);
    outputArea->setStyleSheet(
        "background-color: #0a1a0a; border-radius: 10px; padding: 8px;"
        "color: #8ade8a; font-size: 11px; border: 1px solid #2a5a2a;"
        );
    layout->addWidget(outputArea);

    QPushButton *runBtn = new QPushButton("ВИКОНАТИ");
    runBtn->setStyleSheet(
        "background-color: #1a3a1a; border-radius: 20px; padding: 8px;"
        "color: #2a9e2a; font-weight: bold; font-size: 11px;"
        "border: 1px solid #2a5a2a;"
        );
    layout->addWidget(runBtn);

    helpPanel = nullptr;
    normalHeight = 150;
    expandedHeight = 320;

    auto execute = [this, compactInput]() {
        QString cmd = compactInput->text().trimmed();
        if (!cmd.isEmpty()) {
            if (cmd == "/help") {
                if (!helpExpanded) {
                    showHelpPanel(compactWidget);
                }
                QString result = executeCommand(cmd);
                if (outputArea) outputArea->setText(result);
                compactInput->clear();
            } else {
                if (helpExpanded) {
                    hideHelpPanel(compactWidget);
                }
                QString result = executeCommand(cmd);
                if (outputArea) outputArea->setText(result);
                compactInput->clear();
            }
        }
    };

    connect(runBtn, &QPushButton::clicked, execute);
    connect(compactInput, &QLineEdit::returnPressed, execute);

    QScreen *screen = QApplication::primaryScreen();
    if (screen) {
        QRect geo = screen->geometry();
        compactWidget->move(geo.width() - compactWidget->width() - 20, 60);
    }

    originalGeometry = compactWidget->geometry();

    compactWidget->show();
    this->hide();

    activityTimer = new QTimer(this);
    connect(activityTimer, &QTimer::timeout, this, &MainWindow::updateActiveWindow);
    activityTimer->start(1000);
}

void MainWindow::showHelpPanel(QWidget *parent)
{
    if (helpPanel) return;

    QRect geo = parent->geometry();
    parent->setFixedSize(340, expandedHeight);

    QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(parent->layout());
    if (!layout) return;

    helpPanel = new QTextEdit;
    helpPanel->setReadOnly(true);
    helpPanel->setStyleSheet(
        "background-color: #0a1a0a; border-radius: 10px; padding: 12px;"
        "color: #8ade8a; font-size: 11px; border: 1px solid #2a5a2a;"
        );
    helpPanel->setPlainText(
        "\n  /sound 0-100      змiнити гучнiсть\n"
        "  /clean            очистити тимчасовi файли\n"
        "  /clean recycle    очистити кошик\n"
        "  /kill NAME        закрити програму\n"
        "  /help             показати всi команди\n"
        "\n  ПРИКЛАДИ:\n"
        "    /sound 50\n"
        "    /clean\n"
        "    /kill notepad\n"
        );

    QHBoxLayout *btnLayout = new QHBoxLayout;
    btnLayout->addStretch();

    QPushButton *closeHelpBtn = new QPushButton("ЗАКРИТИ");
    closeHelpBtn->setStyleSheet(
        "background-color: #1a3a1a; border-radius: 15px; padding: 5px 12px;"
        "color: #2a9e2a; font-size: 10px; border: 1px solid #2a5a2a;"
        );
    connect(closeHelpBtn, &QPushButton::clicked, [this, parent]() {
        hideHelpPanel(parent);
    });
    btnLayout->addWidget(closeHelpBtn);

    layout->insertWidget(3, helpPanel);
    layout->insertLayout(4, btnLayout);

    helpExpanded = true;
}

void MainWindow::hideHelpPanel(QWidget *parent)
{
    if (!helpPanel) return;

    delete helpPanel;
    helpPanel = nullptr;

    QLayout *layout = parent->layout();
    if (layout && layout->count() > 4) {
        QLayoutItem *item = layout->takeAt(3);
        delete item;
        item = layout->takeAt(3);
        delete item;
    }

    parent->setFixedSize(340, normalHeight);
    helpExpanded = false;
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if (compactWidget && event->button() == Qt::LeftButton && compactWidget->isVisible()) {
        dragging = true;
        dragPos = event->globalPosition().toPoint() - compactWidget->frameGeometry().topLeft();
        event->accept();
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (compactWidget && dragging && compactWidget->isVisible()) {
        compactWidget->move(event->globalPosition().toPoint() - dragPos);
        event->accept();
    }
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    dragging = false;
    event->accept();
}

void MainWindow::closeApp()
{
    activityTimer->stop();
    showStatistics();
    qApp->quit();
}

void MainWindow::updateActiveWindow()
{
    HWND hwnd = GetForegroundWindow();
    wchar_t title[256];
    GetWindowTextW(hwnd, title, 256);
    QString current = QString::fromWCharArray(title);
    if (current.isEmpty()) current = "Невідомо";

    if (!lastWindow.isEmpty() && lastWindow != current) {
        windowTime[lastWindow] += 1;
    }
    lastWindow = current;
    totalSeconds++;
}

QString MainWindow::formatTime(int seconds)
{
    int h = seconds / 3600;
    int m = (seconds % 3600) / 60;
    int s = seconds % 60;
    if (h > 0) return QString("%1 год %2 хв %3 с").arg(h).arg(m).arg(s);
    if (m > 0) return QString("%1 хв %2 с").arg(m).arg(s);
    return QString("%1 с").arg(s);
}

void MainWindow::showStatistics()
{
    windowTime[lastWindow] += 1;

    QString stats = "СТАТИСТИКА СЕСІЇ\n\n";
    stats += "Загальний час: " + formatTime(totalSeconds) + "\n\n";
    stats += "Активнiсть по програмах:\n";

    for (auto it = windowTime.begin(); it != windowTime.end(); ++it) {
        if (it.value() > 0 && !it.key().isEmpty()) {
            stats += "  " + it.key().left(35) + " : " + formatTime(it.value()) + "\n";
        }
    }

    QMessageBox msg;
    msg.setWindowTitle("WorkWatch");
    msg.setText(stats);
    msg.setStyleSheet("QLabel{min-width: 400px; background-color: #0a0f0a; color: #8ade8a;} QMessageBox{background-color: #0a0f0a;}");
    msg.exec();
}

void MainWindow::setVolume(int percent)
{
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;

    HRESULT hr;
    CoInitialize(NULL);
    IMMDeviceEnumerator *enumerator = NULL;
    IMMDevice *device = NULL;
    IAudioEndpointVolume *volume = NULL;

    CoCreateInstance(__uuidof(MMDeviceEnumerator), NULL, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&enumerator);
    enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &device);
    device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, NULL, (void**)&volume);
    volume->SetMasterVolumeLevelScalar(percent / 100.0f, NULL);

    volume->Release(); device->Release(); enumerator->Release();
    CoUninitialize();
}

void MainWindow::cleanTemp()
{
    QDir(QDir::temp()).removeRecursively();
}

void MainWindow::cleanRecycle()
{
    SHEmptyRecycleBinA(NULL, NULL, SHERB_NOCONFIRMATION | SHERB_NOPROGRESSUI);
}

void MainWindow::killProcess(const QString &name)
{
    system(QString("taskkill /f /im %1.exe").arg(name).toLocal8Bit().data());
}

QString MainWindow::executeCommand(const QString &cmd)
{
    QString c = cmd.trimmed().toLower();
    QString result;

    if (c == "/help") {
        result = "  /sound 0-100      змiнити гучнiсть\n"
                 "  /clean            очистити тимчасовi файли\n"
                 "  /clean recycle    очистити кошик\n"
                 "  /kill NAME        закрити програму\n"
                 "  /help             показати всi команди";
    }

    else if (c.startsWith("/sound ")) {
        int vol = c.mid(7).toInt();
        if (vol >= 0 && vol <= 100) {
            setVolume(vol);
            result = "гучнiсть: " + QString::number(vol) + "%";
        } else result = "помилка: /sound 0-100";
    }

    else if (c == "/clean") {
        cleanTemp();
        result = "тимчасовi файли очищено";
    }

    else if (c == "/clean recycle") {
        cleanRecycle();
        result = "кошик очищено";
    }

    else if (c.startsWith("/kill ")) {
        QString proc = c.mid(6);
        if (!proc.isEmpty()) {
            killProcess(proc);
            result = "завершено: " + proc;
        } else result = "вкажiть процес: /kill notepad";
    }

    else {
        result = "невiдома команда. введiть /help";
    }

    return result;
}
