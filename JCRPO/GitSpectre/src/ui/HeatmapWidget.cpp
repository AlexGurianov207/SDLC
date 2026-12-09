#include "ui/HeatmapWidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>

namespace gitspectre {

namespace {
constexpr int kLeftMargin = 48;
constexpr int kTopMargin = 28;
constexpr int kRightMargin = 12;
constexpr int kBottomMargin = 28;
} // namespace

HeatmapWidget::HeatmapWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumHeight(240);
}

void HeatmapWidget::setHeatmapData(const std::array<std::array<int, 24>, 7>& data) {
    m_data = data;
    m_maxCount = 0;
    for (int d = 0; d < 7; ++d) {
        for (int h = 0; h < 24; ++h) {
            m_maxCount = qMax(m_maxCount, m_data[d][h]);
        }
    }
    update();
}

void HeatmapWidget::clear() {
    m_data = {};
    m_maxCount = 0;
    update();
}

QRectF HeatmapWidget::cellRect(int day, int hour) const {
    const double gridW = qMax(100.0, static_cast<double>(width() - kLeftMargin - kRightMargin));
    const double gridH = qMax(80.0, static_cast<double>(height() - kTopMargin - kBottomMargin));
    const double cw = gridW / 24.0;
    const double ch = gridH / 7.0;
    return QRectF(kLeftMargin + hour * cw + 1.5,
                  kTopMargin + day * ch + 1.5,
                  qMax(4.0, cw - 3.0),
                  qMax(4.0, ch - 3.0));
}

void HeatmapWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    static const char* kDays[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

    QFont labelFont = font();
    labelFont.setPointSize(8);
    p.setFont(labelFont);
    p.setPen(QColor(135, 150, 175));

    // Hour labels
    for (int h = 0; h < 24; h += 2) {
        const QRectF r = cellRect(0, h);
        p.drawText(QRectF(r.left() - 4, 4, 28, 18),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("%1h").arg(h, 2, 10, QLatin1Char('0')));
    }

    // Day rows & cells
    for (int d = 0; d < 7; ++d) {
        const QRectF first = cellRect(d, 0);
        p.setPen(QColor(165, 180, 200));
        p.drawText(QRectF(4, first.top(), kLeftMargin - 10, first.height()),
                   Qt::AlignRight | Qt::AlignVCenter,
                   QLatin1String(kDays[d]));

        const bool isWeekend = (d >= 5);
        for (int h = 0; h < 24; ++h) {
            const int count = m_data[d][h];
            const bool isNight = (h >= 22 || h < 7);
            const bool offHours = isWeekend || isNight;

            QColor fill(30, 38, 52);
            if (count > 0 && m_maxCount > 0) {
                const double ratio = static_cast<double>(count) / m_maxCount;
                if (offHours) {
                    // Amber/Red gradient for crunch/off-hours
                    const int r = static_cast<int>(160 + 85 * ratio);
                    const int g = static_cast<int>(110 - 50 * ratio);
                    const int b = 55;
                    fill = QColor(r, g, b);
                } else {
                    // Blue gradient for regular hours
                    const int r = static_cast<int>(35 + 45 * ratio);
                    const int g = static_cast<int>(75 + 90 * ratio);
                    const int b = static_cast<int>(140 + 110 * ratio);
                    fill = QColor(r, g, b);
                }
            }

            p.setPen(Qt::NoPen);
            p.setBrush(fill);
            p.drawRoundedRect(cellRect(d, h), 3.0, 3.0);
        }
    }

    // Legend at bottom
    p.setPen(QColor(135, 150, 175));
    const int legY = height() - 20;
    p.drawText(QRectF(kLeftMargin, legY, width() - kLeftMargin, 18),
               Qt::AlignLeft | Qt::AlignVCenter,
               QStringLiteral("Рабочие часы: синий   |   Внеурочное время / выходные (Crunch): оранжевый / красный"));
}

void HeatmapWidget::mouseMoveEvent(QMouseEvent* event) {
    static const char* kDays[7] = {"Пн", "Вт", "Ср", "Чт", "Пт", "Сб", "Вс"};
    for (int d = 0; d < 7; ++d) {
        for (int h = 0; h < 24; ++h) {
            if (cellRect(d, h).contains(event->position())) {
                const int count = m_data[d][h];
                const bool offHours = (d >= 5 || h >= 22 || h < 7);
                const QString tip = QStringLiteral("%1 %2:00–%2:59 — %3 коммит(ов)%4")
                                        .arg(QLatin1String(kDays[d]))
                                        .arg(h, 2, 10, QLatin1Char('0'))
                                        .arg(count)
                                        .arg(offHours ? QStringLiteral(" [Внеурочное время]") : QString());
                QToolTip::showText(event->globalPosition().toPoint(), tip, this);
                return;
            }
        }
    }
    QToolTip::hideText();
}

} // namespace gitspectre
