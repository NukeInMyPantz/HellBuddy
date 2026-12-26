#pragma once
// Helldivers-style theme for HellBuddy (colors are at the top of hudCss)
#include <QtWidgets>

class Hud : public QObject {
public:
    using QObject::QObject;
    bool eventFilter(QObject *o, QEvent *e) override {
        if (e->type() != QEvent::Paint) return false;
        auto *w = static_cast<QWidget*>(o);
        QPainter p(w);
        QRect r = w->rect().adjusted(1, 1, -2, -2);
        const QColor gold("#ffd92e");
        const bool slot = w->property("slot").isValid();
        if (!slot) { // window body and frame
            p.fillRect(w->rect(), QColor("#1a222b"));
            p.setPen(QPen(QColor("#56626d"), 3));
            p.drawRect(r);
            p.setPen(QPen(QColor("#a8922c"), 4));
            for (int x = 24; x < 80; x += 10) {
                p.drawLine(x, 8, x + 6, 2);
                p.drawLine(w->width() - x, 8, w->width() - x + 6, 2);
            }
        }
        p.setPen(QPen(gold, 2));
        r.adjust(3, 3, -3, -3);
        const int n = 10;
        for (QPoint c : {r.topLeft(), r.topRight(), r.bottomLeft(), r.bottomRight()}) {
            p.drawLine(c, c + QPoint(c.x() == r.left() ? n : -n, 0));
            p.drawLine(c, c + QPoint(0, c.y() == r.top() ? n : -n));
        }
        if (slot) {
            p.setPen(QColor("#77838e"));
            p.setFont(QFont("Bahnschrift", 6));
            p.drawText(r.adjusted(0, 0, -4, -3), Qt::AlignRight | Qt::AlignBottom,
                       QString("SLOT %1").arg(w->property("slot").toInt(), 2, 10, QChar('0')));
        }
        return false;
    }
};

inline QString hudCss() {
    return "QWidget { background: #1a222b; color: #e8edf2; font-family: Bahnschrift; }"
           "QPushButton { background: #121920; border: 1px solid #3b4650; color: #ffd92e; font-weight: bold; }"
           "QPushButton:hover { border: 2px solid #ffd92e; background: #2c2a17; }"
           "QPushButton:checked { background: #ffd92e; color: #121920; }"
           "QToolTip { background: #121920; color: #ffd92e; border: 1px solid #ffd92e; }"
           "QScrollArea { border: 1px solid #3b4650; }"
           "QScrollBar:vertical { background: #121920; width: 8px; }"
           "QScrollBar::handle:vertical { background: #ffd92e; min-height: 30px; }"
           "QScrollBar::add-line, QScrollBar::sub-line { height: 0; }";
}

inline void hudCommon(QWidget *win) {
    win->setStyleSheet(hudCss());
    // drop the old black per-widget styles so the theme applies
    for (auto *c : win->findChildren<QWidget*>()) c->setStyleSheet("");
}

inline QLabel *hudFooter(const QString &text, QWidget *parent) {
    auto *l = new QLabel(text, parent);
    l->setAlignment(Qt::AlignCenter);
    l->setStyleSheet("background: transparent; color: #ffd92e; font-size: 9px;");
    return l;
}

inline void themeMain(QMainWindow *win) {
    hudCommon(win);
    auto *hud = new Hud(win);
    QWidget *body = win->centralWidget();
    body->installEventFilter(hud);
    body->layout()->setContentsMargins(14, 14, 14, 10);
    for (int i = 0; i < 8; ++i) {
        auto *frame = win->findChild<QFrame*>(QString("stratagem%1").arg(i));
        frame->setProperty("slot", i + 1);
        frame->installEventFilter(hud);
        frame->setStyleSheet("QFrame { background: #161e26; }");
        auto *icon = win->findChild<QPushButton*>(QString("stratagemBtn%1").arg(i));
        icon->setFixedSize(64, 64);
        icon->setIconSize(QSize(54, 54));
        auto *key = win->findChild<QPushButton*>(QString("keybindBtn%1").arg(i));
        key->setFixedSize(64, 24);
        key->setStyleSheet("QPushButton { border: 1px solid #ffd92e; padding: 0 6px; }");
        frame->layout()->setAlignment(icon, Qt::AlignHCenter);
        frame->layout()->setAlignment(key, Qt::AlignHCenter);
    }
    auto *title = win->findChild<QLabel*>("title");
    title->setText("HELLBUDDY");
    title->setStyleSheet("color: #ffd92e; font-size: 18px; font-weight: bold;");
    win->findChild<QPushButton*>("MacroDisabledBtn")->hide(); // does nothing in the code
    body->layout()->addWidget(hudFooter("TACTICAL BINDING OVERLAY // ONLINE", body));
    win->setFixedSize(270, 540);
}

inline void themePicker(QWidget *picker) {
    hudCommon(picker);
    picker->installEventFilter(new Hud(picker));
    auto *layout = qobject_cast<QVBoxLayout*>(picker->layout());
    layout->setContentsMargins(14, 14, 14, 10);
    auto *title = picker->findChild<QLabel*>("title");
    title->setText("SELECT A STRATAGEM // DEPLOYMENT PROTOCOL");
    title->setStyleSheet("font-weight: bold; font-size: 13px;");

    QHash<QString, QString> tabOf;
    QFile f(QCoreApplication::applicationDirPath() + "/stratagems.json");
    if (f.open(QIODevice::ReadOnly)) {
        for (const auto &v : QJsonDocument::fromJson(f.readAll()).array()) {
            QString name = v.toObject()["name"].toString();
            QString cat = v.toObject()["category"].toString();
            QString tab = "OBJECTIVE";
            if (cat.startsWith("Offensive")) tab = name.startsWith("Orbital") ? "ORBITAL" : "EAGLE";
            else if (cat.startsWith("Defensive")) tab = "DEFENSIVE";
            else if (cat.startsWith("Supply"))
                tab = name.contains(QRegularExpression("FRV|Exosuit|Bastion|Maelstrom")) ? "VEHICLES" : "SUPPORT";
            tabOf[name] = tab;
        }
    }

    auto *grid = picker->findChild<QWidget*>("stratagems");
    auto *g = qobject_cast<QGridLayout*>(grid->layout());
    g->setAlignment(Qt::AlignTop | Qt::AlignHCenter);
    QList<QPushButton*> buttons; // in file order
    for (int i = 0; i < g->count(); ++i)
        if (auto *b = qobject_cast<QPushButton*>(g->itemAt(i)->widget())) buttons << b;
    for (auto *b : buttons) { b->setFixedSize(78, 68); b->setIconSize(QSize(54, 54)); }

    auto show = [g, buttons, tabOf](const QString &tab) {
        int n = 0;
        for (auto *b : buttons) {
            g->removeWidget(b);
            bool on = tabOf.value(b->toolTip(), "OBJECTIVE") == tab;
            b->setVisible(on);
            if (on) { g->addWidget(b, n / 5, n % 5); ++n; }
        }
    };

    auto *tabs = new QHBoxLayout;
    auto *group = new QButtonGroup(picker);
    for (const char *t : {"ORBITAL", "EAGLE", "SUPPORT", "DEFENSIVE", "VEHICLES", "OBJECTIVE"}) {
        auto *b = new QPushButton(t, picker);
        b->setCheckable(true);
        b->setMinimumHeight(24);
        group->addButton(b);
        tabs->addWidget(b);
        QObject::connect(b, &QPushButton::clicked, picker, [show, t]() { show(t); });
    }
    layout->insertLayout(1, tabs);
    layout->addWidget(hudFooter("SUPER EARTH STRATAGEM DIRECTORY // ACTIVE SELECTION", picker));
    group->buttons().first()->setChecked(true);
    show("ORBITAL");
    picker->setFixedSize(500, 480);
}
