// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QLinearGradient>
#include <QList>
#include <QMouseEvent>
#include <QPainter>
#include <QPair>
#include <QTimer>
#include <QWheelEvent>
#include <QWidget>
#include <cmath>
#include <functional>

// Bird Launcher home page. All artwork is drawn here.
class BirdHome : public QWidget {
   public:
    std::function<QList<QPair<QString, QString>>()> list;  // id, name
    std::function<void(const QString&)> play, edit, select;
    std::function<void()> add;

    explicit BirdHome(QWidget* parent = nullptr) : QWidget(parent)
    {
        setMinimumSize(560, 380);
        setMouseTracking(true);
        auto timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this] {
            m_tick++;
            update();
        });
        timer->start(80);
    }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        const auto items = list ? list() : QList<QPair<QString, QString>>();
        const int current = indexOf(items);
        scene(p, rect(), 0, true);
        QLinearGradient shade(0, 0, width() * 0.7, 0);
        shade.setColorAt(0, QColor(6, 10, 22, 220));
        shade.setColorAt(1, QColor(6, 10, 22, 0));
        p.fillRect(rect(), shade);

        const int base = height() - cardHeight() - 70;
        text(p, 32, base - 100, 11, QColor(255, 209, 102), QStringLiteral("BIRD LAUNCHER"));
        const QString title = current < 0 ? QStringLiteral("Take off") : items[current].second;
        text(p, 32, base - 56, 30, Qt::white, p.fontMetrics().elidedText(title, Qt::ElideRight, width() / 2));
        m_play = QRect(32, base - 30, 150, 46);
        m_edit = QRect(192, base - 30, 96, 46);
        button(p, m_play, current < 0 ? QStringLiteral("New") : QString::fromUtf8("\u25B6  Play"), QColor(76, 201, 240), QColor(11, 18, 32));
        if (current >= 0)
            button(p, m_edit, QStringLiteral("Edit"), QColor(21, 31, 53, 220), Qt::white);

        m_cards.clear();
        const int w = (width() - 32 * 2 - 14 * 3 - 56) / 3;
        const int top = height() - cardHeight() - 28;
        m_first = qBound(0, m_first, qMax(0, int(items.size()) - 3));
        for (int i = 0; i < 3 && m_first + i < items.size(); i++) {
            const int n = m_first + i;
            const QRect r(32 + i * (w + 14), top, w, cardHeight());
            m_cards.append({ r, items[n].first });
            p.save();
            p.setClipRect(r);
            scene(p, r, n + 1, false);
            p.fillRect(r.adjusted(0, r.height() / 2, 0, 0), QColor(6, 10, 22, 170));
            text(p, r.x() + 14, r.bottom() - 14, 13, Qt::white, items[n].second.left(w / 11));
            p.restore();
            const bool on = n == current, hover = r.contains(m_mouse);
            p.setPen(QPen(on ? QColor(255, 209, 102) : QColor(255, 255, 255, hover ? 150 : 40), on ? 3 : 1));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(r, 8, 8);
        }
        m_add = QRect(width() - 32 - 56, top, 56, cardHeight());
        button(p, m_add, QStringLiteral("+"), QColor(21, 31, 53, 210), QColor(76, 201, 240));
    }

    void mousePressEvent(QMouseEvent* e) override
    {
        const QPoint at = e->position().toPoint();
        const auto items = list ? list() : QList<QPair<QString, QString>>();
        const int current = indexOf(items);
        for (const auto& card : m_cards) {
            if (card.first.contains(at)) {
                m_selected = card.second;
                if (select)
                    select(m_selected);
                update();
                return;
            }
        }
        if ((m_add.contains(at) || (current < 0 && m_play.contains(at))) && add)
            add();
        else if (current >= 0 && m_play.contains(at) && play)
            play(items[current].first);
        else if (current >= 0 && m_edit.contains(at) && edit)
            edit(items[current].first);
    }

    void mouseMoveEvent(QMouseEvent* e) override
    {
        m_mouse = e->position().toPoint();
        update();
    }

    void wheelEvent(QWheelEvent* e) override
    {
        m_first += e->angleDelta().y() < 0 ? 1 : -1;
        update();
    }

   private:
    QList<QPair<QRect, QString>> m_cards;
    QRect m_play, m_edit, m_add;
    QPoint m_mouse;
    QString m_selected;
    int m_first = 0;
    int m_tick = 0;

    int cardHeight() const { return qBound(96, height() / 4, 170); }

    int indexOf(const QList<QPair<QString, QString>>& items) const
    {
        for (int i = 0; i < items.size(); i++)
            if (items[i].first == m_selected)
                return i;
        return items.isEmpty() ? -1 : 0;
    }

    static void text(QPainter& p, int x, int y, int size, const QColor& color, const QString& value)
    {
        QFont f = p.font();
        f.setPointSize(size);
        f.setBold(true);
        p.setFont(f);
        p.setPen(color);
        p.drawText(x, y, value);
    }

    void button(QPainter& p, const QRect& r, const QString& label, QColor fill, const QColor& ink)
    {
        if (r.contains(m_mouse))
            fill = fill.lighter(125);
        p.setPen(Qt::NoPen);
        p.setBrush(fill);
        p.drawRoundedRect(r, 10, 10);
        QFont f = p.font();
        f.setPointSize(13);
        f.setBold(true);
        p.setFont(f);
        p.setPen(ink);
        p.drawText(r, Qt::AlignCenter, label);
    }

    // blocky floating island: grass on top, dirt that narrows downward
    static void island(QPainter& p, int x, int y, int columns, int s)
    {
        for (int c = 0; c < columns; c++) {
            const int edge = qMin(c, columns - 1 - c);
            const int depth = 1 + qMin(edge, 4) + (c * 7) % 2;
            p.fillRect(x + c * s, y, s, s, QColor(61, 190 - (c % 3) * 14, 140));
            for (int d = 1; d <= depth; d++)
                p.fillRect(x + c * s, y + d * s, s, s, QColor(122 - d * 14, 80 - d * 9, 82 - d * 5));
        }
    }

    void scene(QPainter& p, const QRect& r, int variant, bool bird) const
    {
        static const QColor skies[4][2] = { { QColor(24, 32, 78), QColor(240, 130, 110) },
                                            { QColor(16, 58, 96), QColor(110, 205, 230) },
                                            { QColor(48, 24, 80), QColor(215, 110, 180) },
                                            { QColor(10, 40, 48), QColor(90, 190, 140) } };
        QLinearGradient sky(r.topLeft(), r.bottomLeft());
        sky.setColorAt(0, skies[variant % 4][0]);
        sky.setColorAt(1, skies[variant % 4][1]);
        p.fillRect(r, sky);
        const int s = qMax(4, r.width() / 80);
        for (int i = 1; i < 40; i++)
            p.fillRect(r.x() + (i * 137) % qMax(1, r.width()), r.y() + (i * i * 29) % qMax(1, r.height() / 2), 2, 2,
                       QColor(255, 255, 255, 140));
        p.fillRect(r.x() + r.width() * 45 / 100, r.y() + r.height() / 8, s * 7, s * 7, QColor(255, 214, 120));
        const int bob = static_cast<int>(std::sin(m_tick / 9.0 + variant) * s);
        island(p, r.x() + r.width() / 2, r.y() + r.height() * 45 / 100 + bob, 16, s);
        island(p, r.x() + r.width() * 82 / 100, r.y() + r.height() * 30 / 100 - bob, 8, s);
        island(p, r.x() + r.width() / 10, r.y() + r.height() * 68 / 100 - bob, 11, s);
        if (!bird)
            return;
        static const char* art[] = { ".......####.....", "......######....", "......###o##yy..", ".....#######y...",
                                     ".#..########....", ".###########....", "..#########.....", "...#######......" };
        const int bx = r.x() + r.width() * 62 / 100, by = r.y() + r.height() * 18 / 100 + bob * 2;
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 16; x++)
                if (art[y][x] != '.')
                    p.fillRect(bx + x * s, by + y * s, s, s,
                               art[y][x] == '#' ? QColor(76, 201, 240) : art[y][x] == 'y' ? QColor(255, 209, 102) : QColor(11, 18, 32));
    }
};
