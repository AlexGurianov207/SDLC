#pragma once

#include <QWidget>
#include <array>

namespace gitspectre {

/**
 * @brief Hardware-accelerated 7x24 Crunch Heatmap rendered via QPainter (VIEW-UI-01).
 */
class HeatmapWidget : public QWidget {
    Q_OBJECT
public:
    explicit HeatmapWidget(QWidget* parent = nullptr);

    void setHeatmapData(const std::array<std::array<int, 24>, 7>& data);
    void clear();

    QSize minimumSizeHint() const override { return {520, 240}; }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;

private:
    std::array<std::array<int, 24>, 7> m_data{};
    int m_maxCount = 0;

    QRectF cellRect(int day, int hour) const;
};

} // namespace gitspectre
