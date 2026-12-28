#pragma once
// Creep Client v14 home workspace. This file is loaded by MainWindow.cpp.
// The existing Qt launcher, account manager, instance model and skin renderer remain authoritative.
#include <QtWidgets>
#include <QSortFilterProxyModel>
#include "Application.h"
#include "InstanceList.h"
#include "icons/IconList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"
#include "ui/instanceview/InstanceView.h"

namespace creep {
inline QPushButton* navButton(const QString& label, const char* objectName, QWidget* parent)
{
    auto* b = new QPushButton(label, parent);
    b->setObjectName(QString::fromLatin1(objectName));
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::NoFocus);
    return b;
}

inline void install(QMainWindow* win, QWidget* central, QHBoxLayout* root)
{
    auto action = [win](const char* name) { return win->findChild<QAction*>(QString::fromLatin1(name)); };
    auto* addInstance = action("actionAddInstance");
    auto* settings = action("actionSettings");
    auto* help = action("actionHelpButton");
    auto* accounts = action("actionManageAccounts");
    auto* manageSkins = action("actionManageSkins");
    auto* editInstance = action("actionEditInstance");
    auto* launch = action("actionLaunchInstance");

    QWidget* instanceWidget = nullptr;
    QWidget* characterCard = nullptr;
    while (auto* item = root->takeAt(0)) {
        if (auto* widget = item->widget()) {
            if (widget->objectName() == QStringLiteral("creepCharacterCard"))
                characterCard = widget;
            else if (!instanceWidget)
                instanceWidget = widget;
            else
                widget->deleteLater();
        }
        delete item;
    }
    if (!instanceWidget || !characterCard)
        return;

    for (auto* bar : win->findChildren<QToolBar*>())
        bar->hide();
    if (win->statusBar())
        win->statusBar()->hide();
    if (auto* menu = win->menuBar())
        menu->hide();
    if (auto* cat = action("actionCAT"))
        cat->setVisible(false);

    win->setMinimumSize(1040, 680);
    win->resize(1440, 900);
    characterCard->setMinimumWidth(420);
    characterCard->setMaximumWidth(QWIDGETSIZE_MAX);
    characterCard->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    auto* shell = new QWidget(central);
    shell->setObjectName("creepV14Shell");
    auto* shellLayout = new QVBoxLayout(shell);
    shellLayout->setContentsMargins(20, 14, 20, 16);
    shellLayout->setSpacing(14);

    // Single compact top navigation: no icon rail, no second sidebar.
    auto* top = new QFrame(shell);
    top->setObjectName("creepTopBar");
    auto* topLayout = new QHBoxLayout(top);
    topLayout->setContentsMargins(14, 8, 14, 8);
    topLayout->setSpacing(8);

    auto* brand = new QLabel(top);
    brand->setObjectName("creepV14Brand");
    brand->setPixmap(QPixmap(":/creep/logo.png").scaled(42, 42, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    topLayout->addWidget(brand);
    auto* brandText = new QLabel(QStringLiteral("CREEP CLIENT  <span style='color:#48ed83'>V14</span>"), top);
    brandText->setObjectName("creepV14BrandText");
    brandText->setTextFormat(Qt::RichText);
    topLayout->addWidget(brandText);
    topLayout->addSpacing(22);

    auto* pages = new QStackedWidget(shell);
    pages->setObjectName("creepV14Pages");
    auto* home = new QWidget(pages);
    auto* instancesPage = new QWidget(pages);
    auto* modsPage = new QWidget(pages);
    pages->addWidget(home);
    pages->addWidget(instancesPage);
    pages->addWidget(modsPage);

    auto* homeButton = navButton("Home", "creepTopNavActive", top);
    auto* instancesButton = navButton("Instances", "creepTopNav", top);
    auto* modsButton = navButton("Mods", "creepTopNav", top);
    auto* skinsButton = navButton("Skin wardrobe", "creepTopNav", top);
    topLayout->addWidget(homeButton);
    topLayout->addWidget(instancesButton);
    topLayout->addWidget(modsButton);
    topLayout->addWidget(skinsButton);
    topLayout->addStretch();

    auto* accountButton = navButton("Account", "creepTopAccount", top);
    if (accounts)
        QObject::connect(accountButton, &QPushButton::clicked, accounts, &QAction::trigger);
    topLayout->addWidget(accountButton);
    shellLayout->addWidget(top);
    shellLayout->addWidget(pages, 1);

    // Home: profile picker on the left, actual live skin renderer in the centre.
    auto* homeLayout = new QHBoxLayout(home);
    homeLayout->setContentsMargins(0, 0, 0, 0);
    homeLayout->setSpacing(14);

    auto* profilePanel = new QFrame(home);
    profilePanel->setObjectName("creepProfilePanel");
    profilePanel->setFixedWidth(255);
    auto* profileLayout = new QVBoxLayout(profilePanel);
    profileLayout->setContentsMargins(14, 16, 14, 14);
    profileLayout->setSpacing(9);
    auto* profileTitle = new QLabel("YOUR PROFILES", profilePanel);
    profileTitle->setObjectName("creepSectionLabel");
    profileLayout->addWidget(profileTitle);
    auto* profileHint = new QLabel("Choose a Minecraft instance", profilePanel);
    profileHint->setObjectName("creepMuted");
    profileLayout->addWidget(profileHint);
    auto* profileList = new QVBoxLayout;
    profileList->setSpacing(8);
    profileLayout->addLayout(profileList);
    profileLayout->addWidget(navButton("+  Add instance", "creepAddInstance", profilePanel));
    profileLayout->addStretch();
    auto* profileStatus = new QLabel("●  Launcher ready", profilePanel);
    profileStatus->setObjectName("creepReady");
    profileLayout->addWidget(profileStatus);
    homeLayout->addWidget(profilePanel, 0);
    homeLayout->addWidget(characterCard, 1);

    // The old instance list is retained as the full-width Instances page.
    auto* instancesLayout = new QVBoxLayout(instancesPage);
    instancesLayout->setContentsMargins(0, 0, 0, 0);
    auto* instancesHeading = new QLabel("Your instances", instancesPage);
    instancesHeading->setObjectName("creepPageHeading");
    instancesLayout->addWidget(instancesHeading);
    instancesLayout->addWidget(instanceWidget, 1);

    // A practical Mods landing page: select a profile, then open its existing editor.
    auto* modsLayout = new QVBoxLayout(modsPage);
    modsLayout->setContentsMargins(0, 0, 0, 0);
    auto* modsHeading = new QLabel("Mods by profile", modsPage);
    modsHeading->setObjectName("creepPageHeading");
    auto* modsDescription = new QLabel("Choose a profile to open its existing mod and version manager.", modsPage);
    modsDescription->setObjectName("creepMuted");
    auto* modsProfiles = new QVBoxLayout;
    modsProfiles->setSpacing(8);
    modsLayout->addWidget(modsHeading);
    modsLayout->addWidget(modsDescription);
    modsLayout->addLayout(modsProfiles);
    modsLayout->addStretch();

    auto setPage = [=](int index) {
        pages->setCurrentIndex(index);
        homeButton->setObjectName(index == 0 ? "creepTopNavActive" : "creepTopNav");
        instancesButton->setObjectName(index == 1 ? "creepTopNavActive" : "creepTopNav");
        modsButton->setObjectName(index == 2 ? "creepTopNavActive" : "creepTopNav");
        homeButton->style()->unpolish(homeButton); homeButton->style()->polish(homeButton);
        instancesButton->style()->unpolish(instancesButton); instancesButton->style()->polish(instancesButton);
        modsButton->style()->unpolish(modsButton); modsButton->style()->polish(modsButton);
    };
    QObject::connect(homeButton, &QPushButton::clicked, win, [=] { setPage(0); });
    QObject::connect(instancesButton, &QPushButton::clicked, win, [=] { setPage(1); });
    QObject::connect(modsButton, &QPushButton::clicked, win, [=] { setPage(2); });
    QObject::connect(skinsButton, &QPushButton::clicked, win, [=] {
        if (manageSkins) manageSkins->trigger();
    });
    if (addInstance)
        QObject::connect(profilePanel->findChild<QPushButton*>("creepAddInstance"), &QPushButton::clicked, addInstance, &QAction::trigger);
    if (settings) {
        auto* settingsButton = navButton("Settings", "creepTopNav", top);
        topLayout->insertWidget(topLayout->count() - 2, settingsButton);
        QObject::connect(settingsButton, &QPushButton::clicked, settings, &QAction::trigger);
    }
    if (help) {
        auto* helpButton = navButton("Help", "creepTopNav", top);
        topLayout->insertWidget(topLayout->count() - 2, helpButton);
        QObject::connect(helpButton, &QPushButton::clicked, help, &QAction::trigger);
    }

    // Selecting a profile updates the real InstanceView selection, so the existing
    // launch action, selected-instance state and context actions stay in sync.
    auto selectInstance = [=](const QString& id) {
        auto* model = APPLICATION->instances();
        auto* proxy = qobject_cast<QSortFilterProxyModel*>(instanceWidget->property("unused").isValid() ? nullptr : nullptr);
        Q_UNUSED(proxy);
        auto* view = qobject_cast<InstanceView*>(instanceWidget);
        if (!view)
            view = instanceWidget->findChild<InstanceView*>();
        if (!view)
            return;
        auto* proxyModel = qobject_cast<QSortFilterProxyModel*>(view->model());
        for (int i = 0; i < model->count(); ++i) {
            auto* instance = model->at(i);
            if (!instance || instance->id() != id)
                continue;
            QModelIndex index = model->index(i, 0);
            if (proxyModel)
                index = proxyModel->mapFromSource(index);
            if (index.isValid())
                view->selectionModel()->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
            return;
        }
    };

    auto refreshProfiles = [=] {
        while (auto* item = profileList->takeAt(0)) {
            if (item->widget()) item->widget()->deleteLater();
            delete item;
        }
        while (auto* item = modsProfiles->takeAt(0)) {
            if (item->widget()) item->widget()->deleteLater();
            delete item;
        }
        auto* model = APPLICATION->instances();
        for (int i = 0; i < model->count(); ++i) {
            auto* instance = model->at(i);
            if (!instance) continue;
            const QString id = instance->id();
            const QString name = instance->name();
            auto* profile = navButton(name, "creepProfileButton", profilePanel);
            profile->setIcon(APPLICATION->icons()->getIcon(instance->iconKey()));
            profile->setIconSize(QSize(34, 34));
            profile->setToolTip(name);
            QObject::connect(profile, &QPushButton::clicked, win, [=] {
                selectInstance(id);
                setPage(0);
            });
            profileList->addWidget(profile);

            auto* modProfile = navButton(name + "   ›   Open profile mods", "creepModProfileButton", modsPage);
            modProfile->setIcon(APPLICATION->icons()->getIcon(instance->iconKey()));
            QObject::connect(modProfile, &QPushButton::clicked, win, [=] {
                selectInstance(id);
                if (editInstance) editInstance->trigger();
            });
            modsProfiles->addWidget(modProfile);
        }
        if (model->count() == 0) {
            auto* empty = new QLabel("No profiles yet. Add an instance to get started.", profilePanel);
            empty->setObjectName("creepMuted");
            profileList->addWidget(empty);
        }
    };

    // Keep the selected character preview and skin management connected to the
    // existing account/skin system; no mock skin is substituted here.
    if (auto* play = characterCard->findChild<QPushButton*>("creepPlay")) {
        auto* timerLabel = new QLabel("SESSION  00:00:00", characterCard);
        timerLabel->setObjectName("creepSessionTimer");
        if (auto* layout = qobject_cast<QVBoxLayout*>(characterCard->layout()))
            layout->insertWidget(layout->count() - 1, timerLabel);
        auto* clock = new QElapsedTimer;
        auto* ticker = new QTimer(win);
        QObject::connect(play, &QPushButton::clicked, win, [=] {
            if (!clock->isValid() || !ticker->isActive())
                clock->start();
            if (!ticker->isActive())
                ticker->start(1000);
        });
        QObject::connect(ticker, &QTimer::timeout, timerLabel, [=] {
            const qint64 seconds = clock->elapsed() / 1000;
            const qint64 hours = seconds / 3600;
            const qint64 minutes = (seconds / 60) % 60;
            const qint64 secs = seconds % 60;
            timerLabel->setText(QString("SESSION  %1:%2:%3")
                .arg(hours, 2, 10, QLatin1Char('0'))
                .arg(minutes, 2, 10, QLatin1Char('0'))
                .arg(secs, 2, 10, QLatin1Char('0')));
        });
    }

    QObject::connect(APPLICATION->instances(), &QAbstractItemModel::rowsInserted, win, refreshProfiles);
    QObject::connect(APPLICATION->instances(), &QAbstractItemModel::rowsRemoved, win, refreshProfiles);
    QObject::connect(APPLICATION->instances(), &QAbstractItemModel::modelReset, win, refreshProfiles);
    refreshProfiles();

    central->setStyleSheet(R"QSS(
        QWidget { color:#eef8f0; font-family:'Segoe UI'; font-size:10pt; background:#080e0b; }
        #creepV14Shell { background:#080e0b; }
        #creepTopBar { background:#101a14; border:1px solid #263c2d; border-radius:15px; }
        #creepV14Brand { background:transparent; }
        #creepV14BrandText { background:transparent; color:#f0fff3; font-size:13pt; font-weight:900; letter-spacing:2px; }
        #creepTopNav,#creepTopNavActive { background:transparent; color:#a8b9ac; border:1px solid transparent; border-radius:10px; padding:10px 13px; font-weight:700; }
        #creepTopNav:hover { background:#182a1e; color:#effff2; border-color:#31563a; }
        #creepTopNavActive { background:#173b24; color:#aaffc0; border-color:#3e9c5b; }
        #creepTopAccount { background:#193d27; color:#c5ffd2; border:1px solid #3b8c51; border-radius:10px; padding:10px 15px; font-weight:800; }
        #creepProfilePanel { background:#101a14; border:1px solid #293f30; border-radius:17px; }
        #creepSectionLabel { color:#9db9a3; font-size:9pt; font-weight:900; letter-spacing:2px; }
        #creepMuted { color:#91a598; background:transparent; }
        #creepReady { color:#68ed91; background:transparent; font-size:9pt; font-weight:700; }
        #creepProfileButton,#creepModProfileButton { text-align:left; background:#142219; border:1px solid #2a4431; border-radius:11px; padding:12px; color:#e8f7eb; font-weight:700; }
        #creepProfileButton:hover,#creepModProfileButton:hover { background:#1b3523; border-color:#4bc875; }
        #creepAddInstance { text-align:left; background:#0d1711; border:1px dashed #3b744a; border-radius:10px; padding:11px; color:#aaf6bb; font-weight:700; }
        #creepPageHeading { color:#effff2; font-size:22pt; font-weight:900; padding:5px 2px 12px; background:transparent; }
        #creepSessionTimer { color:#9cf5b1; background:transparent; font-size:9pt; font-weight:800; letter-spacing:1px; qproperty-alignment: 'AlignCenter'; }
        #creepCharacterCard { background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #101b14,stop:0.55 #0d1711,stop:1 #14251a); border:1px solid #3a7650; border-radius:20px; }
        #creepCharacterEyebrow { color:#55e982; font-weight:900; letter-spacing:2px; }
        #creepCharacterTitle { color:#f0fff3; font-size:22pt; font-weight:900; }
        #creepCharacterSub { color:#9cb5a2; font-size:10pt; }
        #creepCharacterFooter { color:#819a87; font-size:8pt; }
        #creepPlay { background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #54f486,stop:1 #18bd60); color:#06170b; font-size:15pt; font-weight:950; border:1px solid #8dffad; border-radius:13px; padding:14px 24px; }
        #creepPlay:hover { background:#9bffb4; }
        QPushButton:focus { outline:none; }
        QToolTip { background:#14271a; color:#f0fff3; border:1px solid #4bd779; padding:7px; }
    )QSS");

    auto* oldLayout = qobject_cast<QVBoxLayout*>(central->layout());
    if (!oldLayout) {
        oldLayout = new QVBoxLayout(central);
        oldLayout->setContentsMargins(0,0,0,0);
    }
    oldLayout->addWidget(shell);
    setPage(0);
}
} // namespace creep
