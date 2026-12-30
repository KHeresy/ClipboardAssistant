#include "ClipboardAssistant.h"
#include <QClipboard>
#include <QApplication>
#include <QPluginLoader>
#include <QDir>
#include <QMessageBox>
#include <QCloseEvent>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QDialog>
#include <QSettings>
#include <QThread>
#include <QPainter>
#include <QScreen>
#include <windows.h> 
#include "Setting.h"
#include <QBuffer>
#include <QImageReader>
#include <QRegularExpression>
#include <QNetworkRequest>
#include <QInputDialog>
#include <QTimer>
#include <QMimeDatabase>
#include <QMimeType>
#include <QFileInfo>
#include <QWheelEvent>
#include <QUuid>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFileDialog>
#include <QFile>
#include <QDebug>
#include <QGraphicsOpacityEffect>
#include "RegExAssistant.h"
#include "ExternalAppAssistant.h"
#include "TextInputAssistant.h"
#include "ActionSetSettings.h"
#include "PipelineExecutor.h"
#include <QDialogButtonBox>
#include <QTextCursor>
#include <QTextBlock>
#include <QTextFragment>
#include <QTextImageFormat>
#include <QTextDocument>

void ClipboardAssistant::sendCtrlKey(char key) {
    INPUT inputs[10]; ZeroMemory(inputs, sizeof(inputs)); int n = 0;
    auto rel = [&](WORD v) { inputs[n].type = INPUT_KEYBOARD; inputs[n].ki.wVk = v; inputs[n++].ki.dwFlags = KEYEVENTF_KEYUP; };
    rel(VK_CONTROL); rel(VK_MENU); rel(VK_SHIFT); rel(VK_LWIN);
    inputs[n].type = INPUT_KEYBOARD; inputs[n++].ki.wVk = VK_CONTROL;
    inputs[n].type = INPUT_KEYBOARD; inputs[n++].ki.wVk = (WORD)key;
    inputs[n].type = INPUT_KEYBOARD; inputs[n].ki.wVk = (WORD)key; inputs[n++].ki.dwFlags = KEYEVENTF_KEYUP;
    inputs[n].type = INPUT_KEYBOARD; inputs[n].ki.wVk = VK_CONTROL; inputs[n++].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(n, inputs, sizeof(INPUT));
}
void ClipboardAssistant::sendCtrlC() { sendCtrlKey('C'); }
void ClipboardAssistant::sendCtrlV() { sendCtrlKey('V'); }

ClipboardAssistant::ClipboardAssistant(QWidget *parent) : QWidget(parent), ui(new Ui::ClipboardAssistantClass) {
    QApplication::setQuitOnLastWindowClosed(false);
    ui->setupUi(this);
    ui->textOutput->setReadOnly(true);
    setWindowIcon(QIcon(":/ClipboardAssistant/app_icon.png"));
    m_networkManager = new QNetworkAccessManager(this);
    connect(QApplication::clipboard(), &QClipboard::dataChanged, this, &ClipboardAssistant::onClipboardChanged);
    onClipboardChanged();
    connect(ui->btnCopyOutput, &QPushButton::clicked, this, &ClipboardAssistant::onBtnCopyOutputClicked);
    connect(ui->btnPaste, &QPushButton::clicked, this, &ClipboardAssistant::onBtnPasteClicked);
    connect(ui->btnSettings, &QPushButton::clicked, this, &ClipboardAssistant::onBtnSettingsClicked);
    connect(ui->btnAddActionSet, &QPushButton::clicked, this, &ClipboardAssistant::onBtnAddActionSetClicked);
    connect(ui->btnImportActionSet, &QPushButton::clicked, this, &ClipboardAssistant::onBtnImportActionSetClicked);
    connect(ui->btnExportAll, &QPushButton::clicked, this, &ClipboardAssistant::onBtnExportAllClicked);
    connect(ui->btnCancel, &QPushButton::clicked, this, &ClipboardAssistant::onBtnCancelClicked);
    connect(ui->checkAlwaysOnTop, &QCheckBox::toggled, this, &ClipboardAssistant::onCheckAlwaysOnTopToggled);
    connect(ui->spinInputFontSize, &QSpinBox::valueChanged, this, &ClipboardAssistant::onSpinInputFontSizeChanged);
    connect(ui->spinOutputFontSize, &QSpinBox::valueChanged, this, &ClipboardAssistant::onSpinOutputFontSizeChanged);
    ui->textClipboard->installEventFilter(this); ui->textOutput->installEventFilter(this);
    ui->textClipboard->viewport()->installEventFilter(this); ui->textOutput->viewport()->installEventFilter(this);
    
    m_progressTimer = new QTimer(this);
    m_progressTimer->setSingleShot(true);
    connect(m_progressTimer, &QTimer::timeout, this, &ClipboardAssistant::showProgressDialog);

    connect(ui->listActionSets->model(), &QAbstractItemModel::rowsMoved, this, [this](const QModelIndex &, int, int, const QModelIndex &, int) {
        QTimer::singleShot(0, this, [this]() {
            saveSettings();
            updateActionSetShortcuts();
        });
    });

    loadModules(); reloadActionSets(); setupTrayIcon(); loadSettings();
    if (ui->splitter_horizontal->sizes().isEmpty() || ui->splitter_horizontal->sizes().at(0) == 0) {
        int w = width() / 2; ui->splitter_horizontal->setSizes({w, w});
    }
}
ClipboardAssistant::~ClipboardAssistant() {
    unregisterGlobalHotkey();
    stopActivePipelineAndModules();
    m_modules.clear();
    delete m_regexAssistant;
    m_regexAssistant = nullptr;
    delete m_externalAppAssistant;
    m_externalAppAssistant = nullptr;
    delete m_textInputAssistant;
    m_textInputAssistant = nullptr;
    for (QPluginLoader* loader : m_pluginLoaders) {
        if (!loader) continue;
        loader->unload();
        delete loader;
    }
    m_pluginLoaders.clear();
    delete ui;
}

void ClipboardAssistant::stopActivePipelineAndModules() {
    closeProgressReporter();
    if (m_currentExecutor) {
        m_currentExecutor->stop();
        m_currentExecutor = nullptr;
    }
    if (m_activeModule) {
        m_activeModule->abort();
        m_activeModule = nullptr;
    }
    for (const auto& info : m_modules) {
        if (info.module) {
            info.module->abort();
        }
    }
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

void ClipboardAssistant::updateActionSetShortcuts() {
    unregisterGlobalHotkey();
    qDeleteAll(m_localShortcuts); m_localShortcuts.clear();
    int dIdx = 1;
    for (int i = 0; i < ui->listActionSets->count(); ++i) {
        QListWidgetItem* item = ui->listActionSets->item(i);
        QString uid = item->data(Qt::UserRole).toString();
        if (!m_actionSetMap.contains(uid)) continue;
        ActionSetInfo& info = m_actionSetMap[uid];
        
        QStringList shortcuts;
        if (dIdx <= 9) {
            QString ks = QString("Ctrl+%1").arg(dIdx);
            shortcuts << ks;
            QShortcut* sc = new QShortcut(QKeySequence(ks), this);
            connect(sc, &QShortcut::activated, [this, uid]() { onRunActionSet(nullptr, uid); });
            m_localShortcuts.append(sc); dIdx++;
        }
        if (!info.customShortcut.isEmpty()) {
            shortcuts << (info.customShortcut.toString() + (info.isCustomShortcutGlobal ? " (G)" : " (L)"));
            if (!info.isCustomShortcutGlobal) {
                QShortcut* sc = new QShortcut(info.customShortcut, this);
                connect(sc, &QShortcut::activated, [this, uid]() { onRunActionSet(nullptr, uid); });
                m_localShortcuts.append(sc);
            }
        }
        
        if (info.lblContent) {
            QString html = QString("<div align='center'>" 
                                   "<b style='font-size:11pt; color:black; background:transparent;'>%1</b><br/>" 
                                   "<span style='font-size:8pt; color:#666666; background:transparent;'>%2</span>" 
                                   "</div>").arg(info.name.toHtmlEscaped(), shortcuts.join(" / ").toHtmlEscaped());
            info.lblContent->setText(html);
        }
    }
    registerGlobalHotkey();
}

void ClipboardAssistant::closeEvent(QCloseEvent *e) { saveSettings(); if (m_trayIcon->isVisible()) { hide(); e->ignore(); } }
void ClipboardAssistant::showEvent(QShowEvent *e) {
    closeProgressReporter();
    QWidget::showEvent(e);
}
void ClipboardAssistant::keyPressEvent(QKeyEvent *e) {
    if (e->key() == Qt::Key_Escape) {
        QSettings s("Heresy", "ClipboardAssistant");
        if (s.value("CloseOnEsc", false).toBool()) { hide(); return; }
    }
    QWidget::keyPressEvent(e);
}
void ClipboardAssistant::onTrayIconActivated(QSystemTrayIcon::ActivationReason r) { if (r == QSystemTrayIcon::DoubleClick) { show(); activateWindow(); } }

void ClipboardAssistant::loadSettings() {
    QSettings s("Heresy", "ClipboardAssistant"); restoreGeometry(s.value("geometry").toByteArray());
    ui->splitter_horizontal->restoreState(s.value("splitter_horizontal").toByteArray()); ui->splitter->restoreState(s.value("splitter_vertical").toByteArray());
    bool ontap = s.value("AlwaysOnTop", false).toBool(); ui->checkAlwaysOnTop->setChecked(ontap); onCheckAlwaysOnTopToggled(ontap);
    int inS = s.value("InputFontSize", 10).toInt(); ui->spinInputFontSize->setValue(inS); onSpinInputFontSizeChanged(inS);
    int outS = s.value("OutputFontSize", 10).toInt(); ui->spinOutputFontSize->setValue(outS); onSpinOutputFontSizeChanged(outS);
    registerGlobalHotkey();
}

void ClipboardAssistant::saveSettings() {
    QSettings s("Heresy", "ClipboardAssistant"); s.setValue("geometry", saveGeometry());
    s.setValue("splitter_horizontal", ui->splitter_horizontal->saveState()); s.setValue("splitter_vertical", ui->splitter->saveState());
    s.setValue("AlwaysOnTop", ui->checkAlwaysOnTop->isChecked()); s.setValue("InputFontSize", ui->spinInputFontSize->value()); s.setValue("OutputFontSize", ui->spinOutputFontSize->value());

    s.remove("Actions");
    s.beginWriteArray("Actions");
    for (int i = 0; i < ui->listActionSets->count(); ++i) {
        s.setArrayIndex(i);
        QString uid = ui->listActionSets->item(i)->data(Qt::UserRole).toString();
        ActionSetInfo& info = m_actionSetMap[uid];
        s.setValue("ActionSetId", info.actionSetId);
        s.setValue("Name", info.name);
        s.setValue("Shortcut", info.customShortcut.toString());
        s.setValue("IsGlobal", info.isCustomShortcutGlobal);
        s.setValue("IsAutoCopy", info.isAutoCopy);
        s.setValue("IsCaptureScreen", info.isCaptureScreen);
        s.setValue("IsCaptureCopy", info.isCaptureCopy);
        s.setValue("CompletionAction", info.completionAction);
        s.setValue("AutoClose", info.autoClose);
        s.setValue("StartHidden", info.startHidden);
        
        s.beginWriteArray("Steps");
        for (int j = 0; j < info.actions.size(); ++j) {
            s.setArrayIndex(j);
            s.setValue("Module", info.actions[j].moduleId);
            s.beginGroup("Params");
            for (auto it = info.actions[j].parameters.begin(); it != info.actions[j].parameters.end(); ++it) {
                s.setValue(it.key(), it.value());
            }
            s.endGroup();
        }
        s.endArray();
    }
    s.endArray();
}

void ClipboardAssistant::onCheckAlwaysOnTopToggled(bool c) { setWindowFlags(c ? (windowFlags() | Qt::WindowStaysOnTopHint) : (windowFlags() & ~Qt::WindowStaysOnTopHint)); show(); }
void ClipboardAssistant::onSpinInputFontSizeChanged(int s) {
    if (!m_currentImage.isNull()) {
        QTextBlock block = ui->textClipboard->document()->begin();
        while (block.isValid()) {
            for (QTextBlock::iterator it = block.begin(); !it.atEnd(); ++it) {
                QTextFragment fragment = it.fragment();
                if (fragment.isValid()) {
                    QTextImageFormat fmt = fragment.charFormat().toImageFormat();
                    if (fmt.isValid()) {
                        double scale = s / 10.0;
                        fmt.setWidth(m_currentImage.width() * scale);
                        fmt.setHeight(m_currentImage.height() * scale);
                        QTextCursor helper(block);
                        helper.setPosition(fragment.position());
                        helper.setPosition(fragment.position() + fragment.length(), QTextCursor::KeepAnchor);
                        helper.setCharFormat(fmt);
                    }
                }
            }
            block = block.next();
        }
    }
    QFont f = ui->textClipboard->font();
    f.setPointSize(s);
    ui->textClipboard->setFont(f);
}
void ClipboardAssistant::onSpinOutputFontSizeChanged(int s) { QFont f = ui->textOutput->font(); f.setPointSize(s); ui->textOutput->setFont(f); }

bool ClipboardAssistant::eventFilter(QObject *w, QEvent *e) {
    if (e->type() == QEvent::Wheel) {
        QWheelEvent *we = static_cast<QWheelEvent*>(e);
        if (we->modifiers() & Qt::ControlModifier) {
            int d = we->angleDelta().y() > 0 ? 1 : -1;
            if (w == ui->textClipboard || w == ui->textClipboard->viewport()) ui->spinInputFontSize->setValue(ui->spinInputFontSize->value() + d);
            else if (w == ui->textOutput || w == ui->textOutput->viewport()) ui->spinOutputFontSize->setValue(ui->spinOutputFontSize->value() + d);
            return true;
        }
    }
    return QWidget::eventFilter(w, e);
}

bool ClipboardAssistant::nativeEvent(const QByteArray &et, void *m, qintptr *r) {
    MSG* msg = static_cast<MSG*>(m);
    if (msg->message == WM_HOTKEY) {
        // Send a dummy key event to prevent IME switching (e.g. Ctrl+Shift)
        // by breaking the "only modifiers pressed" sequence.
        INPUT input[2] = {};
        input[0].type = INPUT_KEYBOARD;
        input[0].ki.wVk = 0xFF; // Unassigned key
        input[0].ki.dwFlags = 0;
        input[1].type = INPUT_KEYBOARD;
        input[1].ki.wVk = 0xFF;
        input[1].ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(2, input, sizeof(INPUT));

        int id = (int)msg->wParam;
        if (id == HOTKEY_ID_MAIN) {
            bool shouldAutoCopy = false;
            QSettings s("Heresy", "ClipboardAssistant");
            shouldAutoCopy = s.value("AutoCopy", false).toBool();

            auto act = [this]() {
                show(); 
                activateWindow();
            };

            if (shouldAutoCopy) {
                QTimer::singleShot(50, [this, act]() { sendCtrlC(); QTimer::singleShot(300, this, [act]() { act(); }); });
            } else act();
            return true;
        } else if (id == HOTKEY_ID_CAPTURE) {
            onCaptureHotkey();
            return true;
        } else if (m_hotkeyMap.contains(id)) {
            ActionSetInfo info = m_hotkeyMap[id];
            
            auto act = [this, info]() {
                if (!info.startHidden) {
                    show(); activateWindow();
                }
                if (info.mainButton && info.mainButton->isEnabled()) onRunActionSet(nullptr, info.actionSetId);
            };

            if (info.isAutoCopy) {
                QTimer::singleShot(50, [this, act]() { sendCtrlC(); QTimer::singleShot(300, this, [act]() { act(); }); });
            } else act();
            return true;
        }
    }
    return false;
}

void ClipboardAssistant::onCaptureHotkey() {
    QMimeData* data = captureScreenRegion(false); // 通常熱鍵觸發時主視窗本來就是隱藏的，不強制恢復
    if (data) {
        QApplication::clipboard()->setMimeData(data);
        
        QSettings s("Heresy", "ClipboardAssistant");
        if (s.value("ShowAfterCapture", false).toBool()) {
            show();
            activateWindow();
        }
    }
}

// --- SelectionState Definition ---
struct SelectionState {
    QRect selectionRect; // Global logical coordinates
    bool isSelecting = false;
    QPoint startPoint; // Global logical coordinates
    bool accepted = false;
    QList<SnippetOverlay*> overlays;
};

QMimeData* ClipboardAssistant::captureScreenRegion(bool restoreWindow) {
    bool wasVisible = isVisible();
    if (wasVisible) {
        hide();
        QApplication::processEvents();
        QThread::msleep(250);
    }

    QMimeData* resultData = nullptr;
    QList<QScreen*> screens = QGuiApplication::screens();
    if (!screens.isEmpty()) {
        QRect totalGeo;
        qreal maxDpr = 1.0;
        for (QScreen* screen : screens) {
            totalGeo = totalGeo.united(screen->geometry());
            if (screen->devicePixelRatio() > maxDpr) maxDpr = screen->devicePixelRatio();
        }

        QPixmap fullCanvas(totalGeo.size() * maxDpr);
        fullCanvas.setDevicePixelRatio(maxDpr);
        fullCanvas.fill(Qt::black);

        {
            QPainter p(&fullCanvas);
            for (QScreen* screen : screens) {
                QPixmap screenPixmap = screen->grabWindow(0);
                screenPixmap.setDevicePixelRatio(screen->devicePixelRatio());
                p.drawPixmap(screen->geometry().topLeft() - totalGeo.topLeft(), screenPixmap);
            }
        }

        SelectionState state;
        QEventLoop loop;
        QTimer escapePollTimer;
        escapePollTimer.setInterval(30);
        connect(&escapePollTimer, &QTimer::timeout, &loop, [&]() {
            if ((GetAsyncKeyState(VK_ESCAPE) & 0x8000) == 0) return;

            state.isSelecting = false;
            state.accepted = false;
            for (auto overlay : state.overlays) {
                if (overlay && overlay->isVisible()) {
                    overlay->reject();
                }
            }
        });
        escapePollTimer.start();
        for (QScreen* screen : screens) {
            SnippetOverlay* overlay = new SnippetOverlay(fullCanvas, screen->geometry(), totalGeo, &state);
            overlay->setScreen(screen);
            state.overlays.append(overlay);
            // When one overlay is finished (accepted or rejected), close all and quit the loop.
            connect(overlay, &QDialog::finished, &loop, [&]() {
                for (auto o : state.overlays) {
                    if (o->isVisible()) {
                        o->blockSignals(true);
                        o->hide();
                        o->blockSignals(false);
                    }
                }
                loop.quit();
            });
            overlay->show();
        }
        
        loop.exec();
        escapePollTimer.stop();

        if (state.accepted) {
            // Get selected pixmap from any overlay (since they share state and canvas)
            QPixmap result = state.overlays.first()->selectedPixmap();
            if (!result.isNull()) {
                resultData = new QMimeData();
                resultData->setImageData(result.toImage());
            }
        }

        // Clean up overlays
        qDeleteAll(state.overlays);
    }

    if (wasVisible && restoreWindow) {
        show();
        activateWindow();
    }
    return resultData;
}

void ClipboardAssistant::onClipboardChanged() {
    const QMimeData* d = QApplication::clipboard()->mimeData();
    if (!d) return;
    
    m_currentHtml.clear(); m_pendingDownloads.clear(); m_currentImage = QImage();
    if (d->hasImage()) {
        m_currentImage = qvariant_cast<QImage>(d->imageData());
        if (!m_currentImage.isNull()) {
            QByteArray ba; QBuffer buf(&ba); buf.open(QIODevice::WriteOnly); m_currentImage.save(&buf, "PNG");
            ui->textClipboard->setHtml(QString("<img src='data:image/png;base64,%1' />").arg(QString::fromLatin1(ba.toBase64())));
        } else ui->textClipboard->setText(tr("[Invalid Image]"));
    } else if (d->hasHtml()) { m_currentHtml = d->html(); ui->textClipboard->setHtml(m_currentHtml); processHtmlImages(m_currentHtml); } 
    else if (d->hasText()) ui->textClipboard->setText(d->text());
    else ui->textClipboard->setText(tr("[Unknown]"));
    updateButtonsState();
}

void ClipboardAssistant::updateButtonsState() {
    const QMimeData* d = QApplication::clipboard()->mimeData();
    IClipboardModule::DataTypes cT = IClipboardModule::None;
    if (d->hasText() || d->hasHtml()) cT |= IClipboardModule::Text;
    if (d->hasImage()) cT |= IClipboardModule::Image;
    if (d->hasUrls()) {
        cT |= IClipboardModule::File; QMimeDatabase db;
        for (const QUrl& u : d->urls()) if (db.mimeTypeForFile(u.toLocalFile()).name().startsWith("image/")) { cT |= IClipboardModule::Image; break; }
    }
    for (auto it = m_actionSetMap.begin(); it != m_actionSetMap.end(); ++it) {
        if (it.value().mainButton) {
            if (it.value().actions.isEmpty()) {
                it.value().mainButton->setEnabled(false);
                continue;
            }
            IClipboardModule* firstModule = nullptr;
            for (auto& mi : m_modules) {
                if (!mi.module) continue;
                if (mi.module->id() == it.value().actions[0].moduleId) {
                    firstModule = mi.module;
                    break;
                }
            }
            if (firstModule) {
                bool isEnabled = (firstModule->supportedInputs() & cT) != IClipboardModule::None;
                if (it.value().isAutoCopy || it.value().isCaptureScreen) {
                    isEnabled = true;
                }
                it.value().mainButton->setEnabled(isEnabled);
                
                QGraphicsOpacityEffect* effect = qobject_cast<QGraphicsOpacityEffect*>(it.value().mainButton->graphicsEffect());
                if (!isEnabled) {
                    if (!effect) {
                        effect = new QGraphicsOpacityEffect(it.value().mainButton);
                        it.value().mainButton->setGraphicsEffect(effect);
                    }
                    effect->setOpacity(0.33);
                } else {
                    if (effect) {
                        effect->setOpacity(1.0);
                    }
                }
            } else {
                it.value().mainButton->setEnabled(false);
                QGraphicsOpacityEffect* effect = qobject_cast<QGraphicsOpacityEffect*>(it.value().mainButton->graphicsEffect());
                if (!effect) {
                    effect = new QGraphicsOpacityEffect(it.value().mainButton);
                    it.value().mainButton->setGraphicsEffect(effect);
                }
                effect->setOpacity(0.5);
            }
        }
    }
}

void ClipboardAssistant::processHtmlImages(QString h) {
    QRegularExpression r("<img\\s+[^>]*src=[\"'](http[^\"']+)[\"'][^>]*>", QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatchIterator i = r.globalMatch(h);
    while (i.hasNext()) {
        QString u = i.next().captured(1);
        if (!m_pendingDownloads.contains(u)) {
            m_pendingDownloads.insert(u); QNetworkRequest req((QUrl(u)));
            req.setHeader(QNetworkRequest::UserAgentHeader, "Mozilla/5.0");
            QNetworkReply* rep = m_networkManager->get(req);
            connect(rep, &QNetworkReply::finished, [this, rep, u]() { onImageDownloaded(rep, u); });
        }
    }
}

void ClipboardAssistant::onImageDownloaded(QNetworkReply* rep, QString u) {
    if (rep->error() == QNetworkReply::NoError) {
        QImage img; if (img.loadFromData(rep->readAll())) {
            ui->textClipboard->document()->addResource(QTextDocument::ImageResource, QUrl(u), QVariant(img));
            ui->textClipboard->setHtml(m_currentHtml);
        }
    }
    m_pendingDownloads.remove(u); rep->deleteLater();
}

void ClipboardAssistant::loadModules() {
    stopActivePipelineAndModules();
    m_modules.clear();
    delete m_regexAssistant;
    m_regexAssistant = nullptr;
    delete m_externalAppAssistant;
    m_externalAppAssistant = nullptr;
    delete m_textInputAssistant;
    m_textInputAssistant = nullptr;
    for (QPluginLoader* loader : m_pluginLoaders) {
        if (!loader) continue;
        loader->unload();
        delete loader;
    }
    m_pluginLoaders.clear();
    m_regexAssistant = new RegExAssistant(this); 
    m_modules.append({m_regexAssistant, true, "Built-in", nullptr});
    m_externalAppAssistant = new ExternalAppAssistant(this);
    m_modules.append({m_externalAppAssistant, true, "Built-in", nullptr});
    m_textInputAssistant = new TextInputAssistant(this);
    m_modules.append({ m_textInputAssistant, true, "Built-in", nullptr });

    // Load external modules (DLLs)
    QDir dir(QCoreApplication::applicationDirPath() + "/modules");
    for (const QString& f : dir.entryList({"*.dll"}, QDir::Files)) {
        const QString fullPath = dir.absoluteFilePath(f);
        QPluginLoader* loader = new QPluginLoader(fullPath);
        QObject* p = loader->instance();
        if (p) { 
            IClipboardModule* iM = qobject_cast<IClipboardModule*>(p); 
            if (iM && iM->apiVersion() == IClipboardModuleApiVersion) {
                m_pluginLoaders.append(loader);
                m_modules.append({iM, false, f, loader, QString(), false, IClipboardModuleApiVersion, iM->apiVersion(), QString()});
            } else {
                const int reportedVersion = iM ? iM->apiVersion() : -1;
                const QString loaderErr = loader->errorString();
                QString error = iM
                    ? tr("API version mismatch. Host expects %1, plugin reports %2.").arg(IClipboardModuleApiVersion).arg(reportedVersion)
                    : tr("Plugin does not implement the required IClipboardModule interface.");
                qWarning() << "Failed to load module:" << fullPath
                           << "| reason:" << error
                           << "| expectedApi:" << IClipboardModuleApiVersion
                           << "| reportedApi:" << reportedVersion
                           << "| loaderError:" << loaderErr;
                m_modules.append({nullptr, false, f, nullptr, error, true, IClipboardModuleApiVersion, reportedVersion, loaderErr});
                loader->unload();
                delete loader;
            }
        } else {
            const QString loaderErr = loader->errorString();
            qWarning() << "Failed to load module:" << fullPath
                       << "| expectedApi:" << IClipboardModuleApiVersion
                       << "| loaderError:" << loaderErr;
            m_modules.append({nullptr, false, f, nullptr, loaderErr, true, IClipboardModuleApiVersion, -1, loaderErr});
            delete loader;
        }
    }

    QSettings s("Heresy", "ClipboardAssistant");
    for (const auto& info : m_modules) {
        if (!info.module) continue;
        const QString newGroup = "Modules/" + info.module->id() + "/Global";
        const QString legacyGroup = "Modules/" + info.module->name() + "/Global";
        if (newGroup != legacyGroup) {
            s.beginGroup(newGroup);
            const bool hasNewKeys = !s.childKeys().isEmpty();
            s.endGroup();

            if (!hasNewKeys) {
                s.beginGroup(legacyGroup);
                const QStringList legacyKeys = s.childKeys();
                QVariantMap legacyValues;
                for (const QString& key : legacyKeys) {
                    legacyValues.insert(key, s.value(key));
                }
                s.endGroup();

                if (!legacyValues.isEmpty()) {
                    s.beginGroup(newGroup);
                    for (auto it = legacyValues.cbegin(); it != legacyValues.cend(); ++it) {
                        s.setValue(it.key(), it.value());
                    }
                    s.endGroup();
                    s.remove(legacyGroup);
                }
            }
        }

        s.beginGroup(newGroup);
        QVariantMap globalParams;
        for (const auto& def : info.module->globalParameterDefinitions()) {
            globalParams[def.id] = s.value(def.id, def.defaultValue);
        }
        m_globalSettingsMap[info.module->id()] = globalParams;
        s.endGroup();
    }
}

void ClipboardAssistant::reloadActionSets() {
    unregisterGlobalHotkey(); 
    qDeleteAll(m_localShortcuts); 
    m_localShortcuts.clear();
    m_actionSetMap.clear();
    ui->listActionSets->clear(); 
    
    QSettings s("Heresy", "ClipboardAssistant");
    int size = s.beginReadArray("Actions");
    for (int i = 0; i < size; ++i) {
        s.setArrayIndex(i);
        ActionSetInfo info;
        info.actionSetId = s.value("ActionSetId").toString();
        if (info.actionSetId.isEmpty()) info.actionSetId = QUuid::createUuid().toString();
        info.name = s.value("Name").toString();
        info.customShortcut = QKeySequence(s.value("Shortcut").toString());
        info.isCustomShortcutGlobal = s.value("IsGlobal", false).toBool();
        info.isAutoCopy = s.value("IsAutoCopy", false).toBool();
        info.isCaptureScreen = s.value("IsCaptureScreen", false).toBool();
        info.isCaptureCopy = s.value("IsCaptureCopy", false).toBool();
        info.completionAction = s.value("CompletionAction", 0).toInt();
        info.autoClose = s.value("AutoClose", false).toBool();
        info.startHidden = s.value("StartHidden", false).toBool();
        
        int stepsSize = s.beginReadArray("Steps");
        for (int j = 0; j < stepsSize; ++j) {
            s.setArrayIndex(j);
            ModuleActionInstance step;
            step.moduleId = s.value("Module").toString();
            if (step.moduleId.isEmpty()) step.moduleId = s.value("Plugin").toString(); // 相容舊版本
            s.beginGroup("Params");
            for (const QString& key : s.childKeys()) {
                step.parameters[key] = s.value(key);
            }
            s.endGroup();
            info.actions.append(step);
        }
        s.endArray();
        addActionSetWidget(info);
    }
    s.endArray();
    updateActionSetShortcuts();
    updateButtonsState();
}

void ClipboardAssistant::addActionSetWidget(const ActionSetInfo& f) {
    QListWidgetItem* item = new QListWidgetItem(ui->listActionSets);
    item->setSizeHint(QSize(0, 75));
    item->setData(Qt::UserRole, f.actionSetId);
    m_actionSetMap.insert(f.actionSetId, f);
    setupActionSetWidget(item, m_actionSetMap[f.actionSetId]);
}

void ClipboardAssistant::setupActionSetWidget(QListWidgetItem* item, ActionSetInfo& info) {
    QString asid = info.actionSetId;
    QWidget* row = new QWidget();
    QHBoxLayout* rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(2,2,2,2);
    QLabel* dragHandle = new QLabel("=");
    dragHandle->setFixedWidth(20);
    dragHandle->setAlignment(Qt::AlignCenter);
    dragHandle->setStyleSheet("background-color: #E0E0E0; color: #555555; border-radius: 2px; font-weight: bold;");
    dragHandle->setCursor(Qt::SizeAllCursor);
    dragHandle->setAttribute(Qt::WA_TransparentForMouseEvents);
    rowLayout->addWidget(dragHandle);
    QPushButton* bM = new QPushButton();
    bM->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QVBoxLayout* btnLayout = new QVBoxLayout(bM);
    btnLayout->setContentsMargins(0,0,0,0);
    QLabel* lbl = new QLabel();
    lbl->setAlignment(Qt::AlignCenter);
    lbl->setTextFormat(Qt::RichText);
    lbl->setAttribute(Qt::WA_TransparentForMouseEvents);
    btnLayout->addWidget(lbl);
    rowLayout->addWidget(bM);
    connect(bM, &QPushButton::clicked, [this, asid]() { onRunActionSet(nullptr, asid); });
    info.mainButton = bM;
    info.lblContent = lbl;
    QVBoxLayout* sideLayout = new QVBoxLayout();
    sideLayout->setContentsMargins(0,0,0,0);
    sideLayout->setSpacing(1);
    
    auto createBtn = [&](const QString& text, const QString& tip) {
        QPushButton* b = new QPushButton(text);
        b->setFixedSize(20, 20);
        b->setToolTip(tip);
        b->setStyleSheet("font-size: 8pt; padding: 0px;");
        return b;
    };

    QPushButton* bE = createBtn("⚙️", tr("Edit")); 
    connect(bE, &QPushButton::clicked, [this, asid]() { onEditActionSet(nullptr, asid); });
    
    QPushButton* bExp = createBtn("📤", tr("Export")); 
    connect(bExp, &QPushButton::clicked, [this, asid]() { onExportActionSet(asid); });
    
    QPushButton* bDel = createBtn("❌", tr("Delete")); 
    connect(bDel, &QPushButton::clicked, [this, asid]() { onDeleteActionSet(nullptr, asid); });
    
    sideLayout->addWidget(bE); 
    sideLayout->addWidget(bExp); 
    sideLayout->addWidget(bDel);
    rowLayout->addLayout(sideLayout);
    ui->listActionSets->setItemWidget(item, row);
}

void ClipboardAssistant::onRunActionSet(IClipboardModule*, QString asid) {
    if (!m_actionSetMap.contains(asid)) return;
    const ActionSetInfo& info = m_actionSetMap[asid];
    if (info.actions.isEmpty()) {
        ui->labelStatus->setText(tr("No actions in this set."));
        return;
    }

    QMimeData* inputData = nullptr;

    if (info.isCaptureScreen) {
        inputData = captureScreenRegion(!info.startHidden);
        if (inputData) {
            if (info.isCaptureCopy) {
                // Clipboard takes ownership, so we must clone it
                QMimeData* clone = new QMimeData();
                if (inputData->hasImage()) clone->setImageData(inputData->imageData());
                QApplication::clipboard()->setMimeData(clone);
            }
        } else {
            ui->labelStatus->setText(tr("Capture cancelled or failed."));
            return;
        }
    }

    if (m_activeModule) {
        m_activeModule->abort();
        m_activeModule = nullptr;
    }
    if (m_currentExecutor) m_currentExecutor->stop();
    ui->textOutput->clear();
    ui->btnCancel->setVisible(true);
    ui->progressBar->setVisible(true);
    ui->progressBar->setRange(0, 0);
    
    closeProgressReporter();
    if (!isVisible()) {
        m_progressTimer->start(1000); // Show progress dialog after 1 second if still hidden
    }

    const QMimeData* data = inputData ? inputData : QApplication::clipboard()->mimeData();
    m_currentExecutor = new PipelineExecutor(this, info, data);
    m_currentExecutor->start();

    if (inputData) delete inputData;
}

void ClipboardAssistant::onEditActionSet(IClipboardModule*, QString asid) { 
    if (!m_actionSetMap.contains(asid)) return;
    ActionSetInfo& info = m_actionSetMap[asid];
    QDialog dialog(this); dialog.setWindowTitle(tr("Edit Action Set"));
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    ActionSetSettings* editor = new ActionSetSettings(m_modules, &dialog);
    editor->setName(info.name);
    editor->setShortcut(info.customShortcut);
    editor->setIsGlobal(info.isCustomShortcutGlobal);
    editor->setIsAutoCopy(info.isAutoCopy);
    editor->setIsCaptureScreen(info.isCaptureScreen);
    editor->setIsCaptureCopy(info.isCaptureCopy);
    editor->setCompletionAction(info.completionAction);
    editor->setIsAutoClose(info.autoClose);
    editor->setIsStartHidden(info.startHidden);
    editor->setActions(info.actions);
    layout->addWidget(editor);
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() == QDialog::Accepted) {
        info.name = editor->name();
        info.customShortcut = editor->shortcut();
        info.isCustomShortcutGlobal = editor->isGlobal();
        info.isAutoCopy = editor->isAutoCopy();
        info.isCaptureScreen = editor->isCaptureScreen();
        info.isCaptureCopy = editor->isCaptureCopy();
        info.completionAction = editor->completionAction();
        info.autoClose = editor->isAutoClose();
        info.startHidden = editor->isStartHidden();
        info.actions = editor->getActions();
        saveSettings(); updateActionSetShortcuts(); updateButtonsState();
    }
}

void ClipboardAssistant::onDeleteActionSet(IClipboardModule*, QString asid) { 
    if (QMessageBox::question(this, tr("Confirm"), tr("Delete pipeline?")) == QMessageBox::Yes) { 
        for (int i = 0; i < ui->listActionSets->count(); ++i) {
            if (ui->listActionSets->item(i)->data(Qt::UserRole).toString() == asid) {
                delete ui->listActionSets->takeItem(i); 
                break;
            }
        }
        m_actionSetMap.remove(asid); 
        saveSettings(); 
        updateActionSetShortcuts();
        updateButtonsState();
    } 
}

void ClipboardAssistant::onBtnAddActionSetClicked() {
    QDialog dialog(this); dialog.setWindowTitle(tr("Add Action Set"));
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    ActionSetSettings* editor = new ActionSetSettings(m_modules, &dialog);
    layout->addWidget(editor);
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() == QDialog::Accepted) {
         ActionSetInfo info;
         info.actionSetId = QUuid::createUuid().toString();
         info.name = editor->name();
         info.customShortcut = editor->shortcut();
         info.isCustomShortcutGlobal = editor->isGlobal();
         info.isAutoCopy = editor->isAutoCopy();
         info.isCaptureScreen = editor->isCaptureScreen();
         info.isCaptureCopy = editor->isCaptureCopy();
         info.completionAction = editor->completionAction();
         info.autoClose = editor->isAutoClose();
         info.startHidden = editor->isStartHidden();
         info.actions = editor->getActions();
         addActionSetWidget(info);
         saveSettings(); updateActionSetShortcuts(); updateButtonsState();
    }
}

void ClipboardAssistant::onBtnImportActionSetClicked() {
    QString path = QFileDialog::getOpenFileName(this, tr("Import Action Set"), "", tr("JSON Files (*.json)"));
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::critical(this, tr("Error"), tr("Failed to open file: %1").arg(file.errorString()));
        return;
    }
    
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (doc.isNull()) {
        QMessageBox::critical(this, tr("Error"), tr("Invalid JSON format: %1").arg(parseError.errorString()));
        return;
    }
    
    QStringList reports;
    QMap<QString, QString> usedShortcuts;
    QSettings s("Heresy", "ClipboardAssistant");
    if (s.value("EnableGlobalHotkey", true).toBool()) {
        const QString ks = QKeySequence(s.value("GlobalHotkey", "Ctrl+Alt+V").toString()).toString(QKeySequence::PortableText);
        if (!ks.isEmpty()) usedShortcuts.insert(ks, tr("Main Window"));
    }
    if (s.value("EnableCaptureHotkey", true).toBool()) {
        const QString ks = QKeySequence(s.value("CaptureHotkey", "Ctrl+Alt+S").toString()).toString(QKeySequence::PortableText);
        if (!ks.isEmpty()) usedShortcuts.insert(ks, tr("Screen Capture"));
    }
    for (auto it = m_actionSetMap.cbegin(); it != m_actionSetMap.cend(); ++it) {
        const QString ks = it.value().customShortcut.toString(QKeySequence::PortableText);
        if (!ks.isEmpty()) usedShortcuts.insert(ks, it.value().name);
    }

    auto findModule = [this](const QString& moduleId) -> IClipboardModule* {
        for (const auto& mi : m_modules) {
            if (mi.module && mi.module->id() == moduleId) return mi.module;
        }
        return nullptr;
    };

    auto processObj = [&](const QJsonValue& value) {
        if (!value.isObject()) {
            reports << tr("Skipped: Action entry is not a JSON object.");
            return;
        }
        const QJsonObject obj = value.toObject();
        ActionSetInfo info;
        info.actionSetId = QUuid::createUuid().toString();
        if (!obj.contains("Name") || !obj["Name"].isString() || obj["Name"].toString().trimmed().isEmpty()) {
            reports << tr("Skipped: Missing or invalid 'Name' field.");
            return;
        }
        info.name = obj["Name"].toString().trimmed();

        const QString shortcutStr = obj.value("Shortcut").toString();
        info.customShortcut = QKeySequence(shortcutStr);
        const QString normalizedShortcut = info.customShortcut.toString(QKeySequence::PortableText);
        if (!normalizedShortcut.isEmpty()) {
            if (usedShortcuts.contains(normalizedShortcut)) {
                reports << tr("Action '%1': Shortcut '%2' duplicates '%3'.").arg(info.name, normalizedShortcut, usedShortcuts.value(normalizedShortcut));
            } else {
                usedShortcuts.insert(normalizedShortcut, info.name);
            }
        }

        info.isCustomShortcutGlobal = obj.value("IsGlobal").toBool();
        info.isAutoCopy = obj.value("IsAutoCopy").toBool();
        info.isCaptureScreen = obj.value("IsCaptureScreen").toBool();
        info.isCaptureCopy = obj.value("IsCaptureCopy").toBool();
        info.completionAction = obj.value("CompletionAction").toInt(CA_ShowResult);
        if (info.completionAction < CA_ShowResult || info.completionAction > CA_Paste) {
            reports << tr("Action '%1': Invalid 'CompletionAction' (%2), reset to Show Result.").arg(info.name).arg(info.completionAction);
            info.completionAction = CA_ShowResult;
        }
        info.autoClose = obj.value("AutoClose").toBool();
        info.startHidden = obj.value("StartHidden").toBool();
        
        if (!obj.contains("Steps") || !obj["Steps"].isArray()) {
            reports << tr("Action '%1': Missing or invalid 'Steps' array. Action skipped.").arg(info.name);
            return;
        }

        QJsonArray steps = obj["Steps"].toArray();
        IClipboardModule* prevModule = nullptr;
        for (int i = 0; i < steps.size(); ++i) {
            if (!steps[i].isObject()) {
                reports << tr("Action '%1': Step %2 is not a JSON object. Step skipped.").arg(info.name).arg(i + 1);
                continue;
            }
            QJsonObject sObj = steps[i].toObject();
            QString moduleId = sObj.value("Module").toString();
            if (moduleId.isEmpty()) moduleId = sObj.value("Plugin").toString(); // 相容
            if (moduleId.isEmpty()) {
                reports << tr("Action '%1': Step %2 is missing 'Module' field. Step skipped.").arg(info.name).arg(i + 1);
                continue;
            }
            
            IClipboardModule* module = findModule(moduleId);
            if (!module) {
                reports << tr("Action '%1': Module '%2' not found. Step skipped.").arg(info.name, moduleId);
                continue;
            }

            if (prevModule && (prevModule->supportedOutputs() & module->supportedInputs()) == IClipboardModule::None) {
                reports << tr("Action '%1': Step %2 ('%3') may be incompatible with previous step ('%4').")
                               .arg(info.name).arg(i + 1).arg(module->name(), prevModule->name());
            }

            QVariantMap validatedParams;
            if (sObj.contains("Params") && !sObj["Params"].isObject()) {
                reports << tr("Action '%1': Step %2 'Params' is not an object. Using defaults.").arg(info.name).arg(i + 1);
            } else {
                const QJsonObject rawParams = sObj.value("Params").toObject();
                validatedParams = rawParams.toVariantMap();
                for (const auto& def : module->actionParameterDefinitions()) {
                    if (!rawParams.contains(def.id)) continue;
                    const QJsonValue jv = rawParams.value(def.id);
                    bool validType = true;
                    switch (def.type) {
                    case ParameterType::Bool:
                        validType = jv.isBool();
                        break;
                    case ParameterType::Number:
                        validType = jv.isDouble() && (jv.toDouble() == static_cast<double>(jv.toInt()));
                        break;
                    case ParameterType::Decimal:
                        validType = jv.isDouble();
                        break;
                    case ParameterType::Choice:
                        validType = jv.isString();
                        if (validType && !def.options.isEmpty() && !def.options.contains(jv.toString())) {
                            reports << tr("Action '%1': Step %2 param '%3' value '%4' is not in allowed options.")
                                           .arg(info.name).arg(i + 1).arg(def.id, jv.toString());
                        }
                        break;
                    case ParameterType::String:
                    case ParameterType::Text:
                    case ParameterType::Password:
                    case ParameterType::File:
                    case ParameterType::Directory:
                        validType = jv.isString();
                        break;
                    }
                    if (!validType) {
                        reports << tr("Action '%1': Step %2 param '%3' has invalid type. Reset to default.")
                                       .arg(info.name).arg(i + 1).arg(def.id);
                        validatedParams[def.id] = def.defaultValue;
                    }
                }
            }
            
            ModuleActionInstance step;
            step.moduleId = moduleId;
            step.parameters = validatedParams;
            info.actions.append(step);
            prevModule = module;
        }
        
        if (info.actions.isEmpty()) { reports << tr("Action '%1' has no valid steps and was not imported.").arg(info.name); }
        else { addActionSetWidget(info); }
    };

    if (doc.isArray()) {
        QJsonArray arr = doc.array();
        for (int i = 0; i < arr.size(); ++i) processObj(arr[i]);
    } else if (doc.isObject()) {
        QJsonObject root = doc.object();
        if (root.contains("Actions") && root["Actions"].isArray()) {
            QJsonArray arr = root["Actions"].toArray();
            for (int i = 0; i < arr.size(); ++i) processObj(arr[i]);
        } else {
            processObj(root);
        }
    } else {
        reports << tr("Skipped: JSON root must be an object or array.");
    }
    
    saveSettings();
    updateActionSetShortcuts();
    updateButtonsState();
    
    if (!reports.isEmpty()) {
        QDialog dlg(this); dlg.setWindowTitle(tr("Import Report"));
        QVBoxLayout* l = new QVBoxLayout(&dlg);
        l->addWidget(new QLabel(tr("Issues found during import:")));
        QTextEdit* te = new QTextEdit(&dlg); te->setPlainText(reports.join("\n")); te->setReadOnly(true);
        l->addWidget(te);
        QDialogButtonBox* bb = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg); connect(bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        l->addWidget(bb); dlg.exec();
    } else {
        QMessageBox::information(this, tr("Success"), tr("Import completed successfully."));
    }
}

void ClipboardAssistant::onBtnExportAllClicked() {
    if (m_actionSetMap.isEmpty()) return;

    QString path = QFileDialog::getSaveFileName(this, tr("Export All Action Sets"), "AllActionSets.json", tr("JSON Files (*.json)"));
    if (path.isEmpty()) return;

    QJsonArray array;
    // Iterate through listActionSets to keep the order
    for (int i = 0; i < ui->listActionSets->count(); ++i) {
        QString asid = ui->listActionSets->item(i)->data(Qt::UserRole).toString();
        if (!m_actionSetMap.contains(asid)) continue;
        const ActionSetInfo& info = m_actionSetMap[asid];

        QJsonObject obj;
        obj["Name"] = info.name;
        obj["Shortcut"] = info.customShortcut.toString();
        obj["IsGlobal"] = info.isCustomShortcutGlobal;
        obj["IsAutoCopy"] = info.isAutoCopy;
        obj["IsCaptureScreen"] = info.isCaptureScreen;
        obj["IsCaptureCopy"] = info.isCaptureCopy;
        obj["CompletionAction"] = info.completionAction;
        obj["AutoClose"] = info.autoClose;
        obj["StartHidden"] = info.startHidden;

        QJsonArray steps;
        for (const auto& step : info.actions) {
            QJsonObject sObj;
            sObj["Module"] = step.moduleId;
            sObj["Params"] = QJsonObject::fromVariantMap(step.parameters);
            steps.append(sObj);
        }
        obj["Steps"] = steps;
        array.append(obj);
    }

    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(array).toJson());
        QMessageBox::information(this, tr("Export All"), tr("All Action Sets exported successfully."));
    }
}

void ClipboardAssistant::onExportActionSet(const QString& asid) {
    if (!m_actionSetMap.contains(asid)) return;
    const ActionSetInfo& info = m_actionSetMap[asid];
    
    QString path = QFileDialog::getSaveFileName(this, tr("Export Action Set"), info.name + ".json", tr("JSON Files (*.json)"));
    if (path.isEmpty()) return;
    
    QJsonObject obj;
    obj["Name"] = info.name;
    obj["Shortcut"] = info.customShortcut.toString();
    obj["IsGlobal"] = info.isCustomShortcutGlobal;
    obj["IsAutoCopy"] = info.isAutoCopy;
    obj["IsCaptureScreen"] = info.isCaptureScreen;
    obj["IsCaptureCopy"] = info.isCaptureCopy;
    obj["CompletionAction"] = info.completionAction;
    obj["AutoClose"] = info.autoClose;
    obj["StartHidden"] = info.startHidden;
    
    QJsonArray steps;
    for (const auto& step : info.actions) {
        QJsonObject sObj;
        sObj["Module"] = step.moduleId;
        sObj["Params"] = QJsonObject::fromVariantMap(step.parameters);
        steps.append(sObj);
    }
    obj["Steps"] = steps;
    
    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(obj).toJson());
        QMessageBox::information(this, tr("Export"), tr("Action Set exported successfully."));
    }
}

void ClipboardAssistant::onBtnCopyOutputClicked() { 
    QMimeData* data = new QMimeData();
    data->setText(ui->textOutput->toPlainText());
    data->setHtml(ui->textOutput->toHtml());
    QApplication::clipboard()->setMimeData(data);
}
void ClipboardAssistant::onBtnPasteClicked() { onBtnCopyOutputClicked(); hide(); QTimer::singleShot(500, []() { sendCtrlV(); }); }
void ClipboardAssistant::onBtnSettingsClicked() { Setting dlg(m_modules, this); if (dlg.exec() == QDialog::Accepted) { loadModules(); reloadActionSets(); } }
void ClipboardAssistant::onBtnCancelClicked() { 
    if (m_activeModule) {
        m_activeModule->abort();
        m_activeModule = nullptr;
    }
    if (m_currentExecutor) m_currentExecutor->stop();
    if (m_activeModule) { 
        m_activeModule->abort(); 
        ui->btnCancel->setVisible(false); 
        ui->labelStatus->setText(tr("Cancelled.")); 
        ui->progressBar->setVisible(false); 
        ui->textOutput->append(tr("\n[Cancelled]")); 
        m_activeModule = nullptr; 
    } 
    closeProgressReporter();
}

void ClipboardAssistant::showProgressDialog() {
    if (m_progressDlg || isVisible()) return;
    m_progressDlg = new QProgressDialog(tr("Processing..."), tr("Cancel"), 0, 0, this);
    m_progressDlg->setWindowTitle(tr("Clipboard Assistant"));
    m_progressDlg->setWindowModality(Qt::NonModal);
    m_progressDlg->setMinimumDuration(0);
    connect(m_progressDlg, &QProgressDialog::canceled, this, &ClipboardAssistant::onBtnCancelClicked);
    m_progressDlg->show();
}

void ClipboardAssistant::closeProgressReporter() {
    m_progressTimer->stop();
    if (m_progressDlg) {
        m_progressDlg->close();
        m_progressDlg->deleteLater();
    }
}
void ClipboardAssistant::setupTrayIcon() {
    m_trayIcon = new QSystemTrayIcon(this); 
    m_trayIcon->setIcon(QIcon(":/ClipboardAssistant/app_icon.png"));
    m_trayIcon->setToolTip(tr("Clipboard Assistant")); // Add tooltip
    m_trayMenu = new QMenu(this); 
    m_trayMenu->addAction(tr("Show"), this, &QWidget::show); 
    m_trayMenu->addAction(tr("Settings"), this, &ClipboardAssistant::onBtnSettingsClicked);
    m_trayMenu->addSeparator();
    m_trayMenu->addAction(tr("Quit"), qApp, &QCoreApplication::quit);
    m_trayIcon->setContextMenu(m_trayMenu); m_trayIcon->show(); connect(m_trayIcon, &QSystemTrayIcon::activated, this, &ClipboardAssistant::onTrayIconActivated);
}
bool ClipboardAssistant::registerGlobalHotkey() {
    QSettings s("Heresy", "ClipboardAssistant"); 
    QStringList failedHotkeys;

    bool mainHotkeyEnabled = s.value("EnableGlobalHotkey", true).toBool();
    ui->groupBoxInput->setEnabled(mainHotkeyEnabled);

    if (mainHotkeyEnabled) {
        QKeySequence ks(s.value("GlobalHotkey", "Ctrl+Alt+V").toString());
        if (!registerActionSetHotkey(HOTKEY_ID_MAIN, ks)) {
            failedHotkeys << tr("Main Window: %1").arg(ks.toString());
        }
    }
    
    if (s.value("EnableCaptureHotkey", true).toBool()) {
        QKeySequence ks(s.value("CaptureHotkey", "Ctrl+Alt+S").toString());
        if (!registerActionSetHotkey(HOTKEY_ID_CAPTURE, ks)) {
            failedHotkeys << tr("Screen Capture: %1").arg(ks.toString());
        }
    }

    m_hotkeyMap.clear(); m_nextHotkeyId = 101;
    for (int i = 0; i < ui->listActionSets->count(); ++i) {
        QString uid = ui->listActionSets->item(i)->data(Qt::UserRole).toString();
        if (!m_actionSetMap.contains(uid)) continue;
        ActionSetInfo& info = m_actionSetMap[uid];
        if (!info.customShortcut.isEmpty() && info.isCustomShortcutGlobal) {
            int id = m_nextHotkeyId++; 
            if (!registerActionSetHotkey(id, info.customShortcut)) {
                failedHotkeys << tr("Action '%1': %2").arg(info.name, info.customShortcut.toString());
            }
            m_hotkeyMap.insert(id, info);
        }
    }

    // if (!failedHotkeys.isEmpty()) {
    //     m_trayIcon->showMessage(tr("Hotkey Conflict"), 
    //         tr("Failed to register the following global hotkeys (already in use):\n%1").arg(failedHotkeys.join("\n")),
    //         QSystemTrayIcon::Warning, 5000);
    //     return false;
    // }
    return true;
}

bool ClipboardAssistant::registerActionSetHotkey(int id, const QKeySequence& ks) {
    if (ks.isEmpty()) return true; 
    QString ksStr = ks.toString(QKeySequence::PortableText); UINT m = 0;
    if (ksStr.contains("Ctrl")) m |= MOD_CONTROL; if (ksStr.contains("Alt")) m |= MOD_ALT; if (ksStr.contains("Shift")) m |= MOD_SHIFT; if (ksStr.contains("Meta")) m |= MOD_WIN;
    m |= 0x4000; // MOD_NOREPEAT
    int k = 0; QStringList p = ksStr.split("+"); if (!p.isEmpty()) { QString kp = p.last();
        if (kp.length() == 1) k = kp.at(0).toUpper().unicode();
        else if (kp.startsWith("F")) { bool ok; int f = kp.mid(1).toInt(&ok); if (ok && f >= 1 && f <= 12) k = VK_F1 + (f - 1); }
        else if (kp == "Ins") k = VK_INSERT; else if (kp == "Del") k = VK_DELETE; else if (kp == "Home") k = VK_HOME; else if (kp == "End") k = VK_END;
        else if (kp == "Space") k = VK_SPACE; else if (kp == "Tab") k = VK_TAB;
    }
    if (k != 0) {
        return RegisterHotKey((HWND)winId(), id, m, k);
    }
    return false;
}
void ClipboardAssistant::unregisterGlobalHotkey() { for (int i = HOTKEY_ID_CAPTURE; i < m_nextHotkeyId + 20; ++i) UnregisterHotKey((HWND)winId(), i); }
bool isLikelyMarkdown(const QString& text) {
    // Simple heuristics to detect Markdown
    // Check for headers
    if (text.contains(QRegularExpression("(?m)^#{1,6}\\s"))) return true;
    // Check for bold/italic
    if (text.contains(QRegularExpression("(\\*\\*|__)(?=\\S)(.+?)(?<=\\S)\\1"))) return true;
    // Check for unordered lists
    if (text.contains(QRegularExpression("(?m)^\\s*[-*+]\\s+"))) return true;
    // Check for ordered lists
    if (text.contains(QRegularExpression("(?m)^\\s*\\d+\\.\\s+"))) return true;
    // Check for code blocks
    if (text.contains("```")) return true;
    // Check for blockquotes
    if (text.contains(QRegularExpression("(?m)^>\\s"))) return true;
    // Check for links
    if (text.contains(QRegularExpression("\\[.*?\\]\\(.*?\\)"))) return true;
    
    return false;
}

void ClipboardAssistant::handleModuleOutput(const QString& t, bool a, bool f) { 
    if (!a) ui->textOutput->clear(); 
    ui->textOutput->insertPlainText(t); 
    
    if (m_progressDlg) {
        m_progressDlg->setLabelText(ui->labelStatus->text());
    }

    if (f) {
        QString currentText = ui->textOutput->toPlainText();
        // Only convert to Markdown if it looks like Markdown AND was generated by an AI module (which usually outputs Markdown)
        // OR if it strongly looks like Markdown regardless of source.
        if (isLikelyMarkdown(currentText)) {
             // To preserve single newlines which strictly speaking shouldn't be preserved in CommonMark but users expect it:
             // We can replace single newlines with double spaces + newline, but we must be careful not to break code blocks.
             // For now, let's trust the detection. If it is Markdown, we render it.
             ui->textOutput->setMarkdown(currentText);
        }
    } 
    ui->textOutput->moveCursor(QTextCursor::End); 
}
void ClipboardAssistant::handleModuleError(const QString& m) { 
    ui->btnCancel->setVisible(false); 
    ui->labelStatus->setText(m.isEmpty() ? tr("Cancelled.") : tr("Error.")); 
    ui->progressBar->setVisible(false); 
    m_activeModule = nullptr; 
    closeProgressReporter();
    if (!m.isEmpty()) QMessageBox::critical(this, tr("Error"), m); 
}

// --- SnippetOverlay Implementation ---
SnippetOverlay::SnippetOverlay(const QPixmap& fullCanvas, const QRect& screenGeo, const QRect& totalGeo, SelectionState* state, QWidget* parent)
    : QDialog(parent), m_fullCanvas(fullCanvas), m_screenGeo(screenGeo), m_totalGeo(totalGeo), m_state(state)
{
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::CrossCursor);
    setGeometry(screenGeo);

    QShortcut* escapeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escapeShortcut->setContext(Qt::ApplicationShortcut);
    connect(escapeShortcut, &QShortcut::activated, this, [this]() {
        m_state->isSelecting = false;
        m_state->accepted = false;
        reject();
    });
}

QRect SnippetOverlay::selectedRect() const {
    return m_state->selectionRect.normalized();
}

QPixmap SnippetOverlay::selectedPixmap() const {
    QRect r = selectedRect();
    if (r.isEmpty()) return QPixmap();
    
    // r 是全域邏輯座標，相對於 m_totalGeo.topLeft()
    // 我們需要將其轉換為相對於 m_fullCanvas 左上角 (0,0) 的座標
    r.translate(-m_totalGeo.topLeft());

    qreal dpr = m_fullCanvas.devicePixelRatio();
    QRect pixelRect(
        qRound(r.x() * dpr),
        qRound(r.y() * dpr),
        qRound(r.width() * dpr),
        qRound(r.height() * dpr)
    );
    
    QPixmap result = m_fullCanvas.copy(pixelRect);
    result.setDevicePixelRatio(dpr);
    return result;
}

void SnippetOverlay::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    
    // 繪製對應區域的 Pixmap
    // m_fullCanvas 是全域的，我們需要繪製 m_screenGeo 對應的部分
    // 注意：drawPixmap 的來源矩形（第 4-7 個參數）必須是像素座標
    qreal dpr = m_fullCanvas.devicePixelRatio();
    QRect sourceRect(
        qRound((m_screenGeo.x() - m_totalGeo.x()) * dpr),
        qRound((m_screenGeo.y() - m_totalGeo.y()) * dpr),
        qRound(m_screenGeo.width() * dpr),
        qRound(m_screenGeo.height() * dpr)
    );
    
    painter.drawPixmap(rect(), m_fullCanvas, sourceRect);

    QColor dimColor(0, 0, 0, 120);
    QRect r = selectedRect(); // Global logical
    
    // 將全域的選擇框轉為本地座標
    QRect localR = r.translated(-m_screenGeo.topLeft());

    if (r.isEmpty()) {
        painter.fillRect(rect(), dimColor);
    } else {
        // 繪製遮罩
        painter.fillRect(0, 0, width(), localR.top(), dimColor);
        painter.fillRect(0, localR.bottom() + 1, width(), height() - localR.bottom(), dimColor);
        painter.fillRect(0, localR.top(), localR.left(), localR.height(), dimColor);
        painter.fillRect(localR.right() + 1, localR.top(), width() - localR.right(), localR.height(), dimColor);
        
        painter.setPen(QPen(Qt::red, 2));
        painter.drawRect(localR);
        
        QString sizeText = QString("%1 x %2").arg(r.width()).arg(r.height());
        painter.setPen(Qt::white);
        painter.drawText(localR.topLeft() - QPoint(0, 5), sizeText);
    }
}

void SnippetOverlay::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        m_state->startPoint = event->globalPosition().toPoint();
        m_state->selectionRect = QRect(m_state->startPoint, QSize());
        m_state->isSelecting = true;
        for (auto o : m_state->overlays) o->update();
    }
}

void SnippetOverlay::mouseMoveEvent(QMouseEvent* event) {
    if (m_state->isSelecting) {
        m_state->selectionRect = QRect(m_state->startPoint, event->globalPosition().toPoint());
        for (auto o : m_state->overlays) o->update();
    }
}

void SnippetOverlay::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && m_state->isSelecting) {
        m_state->isSelecting = false;
        m_state->accepted = !selectedRect().isEmpty();
        accept(); 
    }
}

void SnippetOverlay::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        m_state->isSelecting = false;
        m_state->accepted = false;
        reject();
    } else {
        QDialog::keyPressEvent(event);
    }
}