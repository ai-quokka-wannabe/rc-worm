/*
    Copyright (C) 2026 The AiQuokkaWannabe Authors https://github.com/ai-quokka-wannabe/rc-worm

    This program is free software: you can redistribute it and/or modify it under the terms of
    the GNU General Public License as published by the Free Software Foundation, either version
    3 of the License, or (at your option) any later version.

    This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
    without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
    See the GNU General Public License for more details.

    You should have received a copy of the GNU General Public License along with this program.
    If not, see https://www.gnu.org/licenses/.
*/

#include "window.hpp"

#include <QtCore/QStringList>
#include <QtCore/QTimer>
#include <QtGui/QCloseEvent>
#include <QtGui/QColor>
#include <QtGui/QGuiApplication>
#include <QtGui/QKeyEvent>
#include <QtGui/QScreen>
#include <QtGui/QPainter>
#include <QtGui/QPen>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSlider>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace PanelLib
{

    namespace
    {

        // The Grid's own palette: black glass, cyan for the world, orange for its accents, green for
        // the worm, magenta for what is wrong.
        const QColor GLASS{7, 9, 13};
        const QColor INK{214, 245, 255};
        const QColor DIM{120, 140, 150};
        const QColor CYAN{34, 211, 238};
        const QColor ORANGE{249, 115, 22};
        const QColor GREEN{74, 222, 128};
        const QColor MAGENTA{232, 121, 249};

        //! The panel compresses linear radiance with an exponential curve.
        float tone(const float linear) noexcept
        {
            if (!(linear > 0.0f)) {
                return 0.0f;
            }
            return 1.0f - std::exp(-linear);
        }

        int level(const float linear) noexcept
        {
            return std::clamp(static_cast<int>(std::lround(tone(linear) * 255.0f)), 0, 255);
        }

        QString vec3(const float (&v)[3])
        {
            return QStringLiteral("(%1, %2, %3)").arg(v[0], 0, 'f', 2).arg(v[1], 0, 'f', 2).arg(v[2], 0, 'f', 2);
        }

        float length3(const float (&v)[3]) noexcept
        {
            return std::sqrt((v[0] * v[0]) + (v[1] * v[1]) + (v[2] * v[2]));
        }

        //! The normal is in world axes. The worm has no heading to turn it into a direction on the head's plan.
        QString contactText(const TglContact& contact)
        {
            return QStringLiteral("world N xyz %1  at %2  impulse %3 Ns  depth %4  slip %5")
                .arg(vec3(contact.normal))
                .arg(vec3(contact.position))
                .arg(length3(contact.impulse), 0, 'f', 3)
                .arg(contact.depth, 0, 'f', 3)
                .arg(length3(contact.slip), 0, 'f', 2);
        }

        //! The slider's integer as a fraction of the body's bound, in [-1, 1] or [0, 1].
        float fraction(const QSlider& slider) noexcept
        {
            return static_cast<float>(slider.value()) / 100.0f;
        }

    } // namespace

    // ---- EyeView --------------------------------------------------------------------------------

    EyeView::EyeView(const WormLib::EyeStation& station, const std::uint32_t index, QWidget* parent) :
        QWidget(parent),
        m_station(station),
        m_index(index)
    {
        setMinimumSize(260, 130);
    }

    void EyeView::showView(const WormLib::EyeSnapshot& view)
    {
        m_view = view;
        update();
    }

    QSize EyeView::sizeHint() const
    {
        return {260, 130};
    }

    void EyeView::paintEvent(QPaintEvent* const event)
    {
        (void)event;
        QPainter painter{this};
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), GLASS);
        const QRectF frame{8.0, 22.0, width() - 16.0, height() - 30.0};
        painter.setPen(QPen{DIM, 1.0});
        painter.drawRect(frame);
        // The map sits inside the frame by the largest disc's radius, so a sample looking straight
        // back - azimuth pi, the map's edge - is drawn whole rather than cut.
        double largest{4.0};
        for (std::uint32_t sample{0u}; sample < m_station.sample_count; ++sample) {
            largest = std::max(largest, (m_station.acceptance_radians[sample] / (2.0 * std::numbers::pi)) * frame.width());
        }
        const QRectF map{frame.adjusted(largest, largest, -largest, -largest)};
        // The equirectangular map of the body frame: forward (-Z) at the centre, up at the top.
        painter.drawLine(QPointF{map.center().x(), map.top()}, QPointF{map.center().x(), map.bottom()});
        painter.drawLine(QPointF{map.left(), map.center().y()}, QPointF{map.right(), map.center().y()});

        for (std::uint32_t sample{0u}; sample < m_station.sample_count; ++sample) {
            const float* const direction{&m_station.directions[sample * 3u]};
            const float azimuth{std::atan2(direction[0], -direction[2])};
            const float elevation{std::asin(std::clamp(direction[1], -1.0f, 1.0f))};
            const double x{map.center().x() + ((azimuth / std::numbers::pi_v<float>)*(map.width() / 2.0))};
            const double y{map.center().y() - ((elevation / (std::numbers::pi_v<float> / 2.0f)) * (map.height() / 2.0))};
            const double radius{std::max(4.0, (m_station.acceptance_radians[sample] / (2.0 * std::numbers::pi)) * map.width())};

            QColor fill{GLASS};
            if ((sample < m_view.sample_count) && (m_view.channels > 0u)) {
                const float* const values{&m_view.samples[sample * m_view.channels]};
                if (m_view.channels >= 3u) {
                    fill = QColor{level(values[0]), level(values[1]), level(values[2])};
                } else {
                    const int grey{level(values[0])};
                    fill = QColor{grey, grey, grey};
                }
            }
            painter.setBrush(fill);
            painter.setPen(QPen{GREEN, 1.0});
            painter.drawEllipse(QPointF{x, y}, radius, radius);
        }

        painter.setPen(INK);
        QString title{QStringLiteral("eye %1  at %2 m  %3 sample(s) x %4  %5 bit")
                .arg(m_index)
                .arg(vec3(m_station.position))
                .arg(m_station.sample_count)
                .arg(m_station.channels)
                .arg(m_station.quantisation_bits == 0u ? QStringLiteral("un-quantised") : QString::number(m_station.quantisation_bits))};
        if ((m_station.sample_count == 1u) && (m_view.sample_count == 1u)) {
            title += QStringLiteral("   value %1").arg(m_view.samples[0], 0, 'f', 3);
        }
        painter.drawText(QPointF{8.0, 15.0}, title);
        if ((m_station.samples_dropped > 0u) || (m_view.samples_dropped > 0u)) {
            painter.setPen(MAGENTA);
            painter.drawText(QPointF{map.left() + 4.0, map.bottom() - 4.0},
                QStringLiteral("%1 sample(s) dropped").arg(std::max(m_station.samples_dropped, m_view.samples_dropped)));
        }
    }

    // ---- EarView --------------------------------------------------------------------------------

    EarView::EarView(const WormLib::EarStation& station, const std::uint32_t index, QWidget* parent) :
        QWidget(parent),
        m_station(station),
        m_index(index)
    {
        setMinimumSize(360, 130);
    }

    void EarView::showView(const WormLib::EarSnapshot& view, const std::uint64_t tick)
    {
        m_view = view;
        m_tick = tick;
        if (view.arrival_count > 0u) {
            m_last_arrival_count = std::min(view.arrival_count, TGL_EAR_ARRIVALS_MAX);
            for (std::uint32_t index{0u}; index < m_last_arrival_count; ++index) {
                m_last_arrivals[index] = view.arrivals[index];
            }
            m_last_arrival_tick = tick;
        }
        update();
    }

    QSize EarView::sizeHint() const
    {
        return {340, 130};
    }

    void EarView::paintEvent(QPaintEvent* const event)
    {
        (void)event;
        QPainter painter{this};
        painter.fillRect(rect(), GLASS);
        const double label_width{78.0};
        const QRectF grid{8.0 + label_width, 22.0, width() - 16.0 - label_width, height() - 30.0};
        const std::uint32_t bands{std::max(1u, m_station.band_count)};
        const std::uint32_t bins{std::max(1u, m_station.bin_count)};
        const double cell_w{grid.width() / bins};
        const double cell_h{grid.height() / bands};

        for (std::uint32_t band{0u}; band < m_station.band_count; ++band) {
            for (std::uint32_t bin{0u}; bin < m_station.bin_count; ++bin) {
                float energy{0.0f};
                if ((band < m_view.band_count) && (bin < m_view.bin_count)) {
                    energy = m_view.energy[(band * WormLib::SEAM_EAR_BINS_MAX) + bin];
                }
                const int lit{level(energy)};
                const QColor cell{(CYAN.red() * lit) / 255, (CYAN.green() * lit) / 255, (CYAN.blue() * lit) / 255};
                painter.fillRect(QRectF{grid.left() + (bin * cell_w), grid.top() + (band * cell_h), std::ceil(cell_w), std::ceil(cell_h)}, cell);
            }
            painter.setPen(DIM);
            painter.drawText(QRectF{8.0, grid.top() + (band * cell_h), label_width - 4.0, cell_h}, Qt::AlignRight | Qt::AlignVCenter,
                QStringLiteral("%1-%2 kHz").arg(m_station.band_edges_hz[band] / 1000.0f, 0, 'f', 1).arg(m_station.band_edges_hz[band + 1u] / 1000.0f, 0, 'f', 1));
        }
        painter.setPen(QPen{DIM, 1.0});
        painter.drawRect(grid);

        // Cyan for approaching, orange for a steady or increasing distance. New arrivals
        // replace the dimmed columns in this ear, which otherwise last up to 32 world ticks.
        const bool remembered{(m_last_arrival_count > 0u) && (m_tick >= m_last_arrival_tick) && (m_tick - m_last_arrival_tick < 32u)};
        const bool fresh{m_view.arrival_count > 0u};
        const TglArrival* const shown{fresh ? m_view.arrivals : m_last_arrivals};
        const std::uint32_t shown_count{fresh ? m_view.arrival_count : (remembered ? m_last_arrival_count : 0u)};
        for (std::uint32_t arrival{0u}; arrival < shown_count; ++arrival) {
            const TglArrival& a{shown[arrival]};
            if (!(m_station.bin_seconds > 0.0f)) {
                break;
            }
            const double column{a.onset_seconds / m_station.bin_seconds};
            if ((column < 0.0) || (column > bins)) {
                continue;
            }
            const double x{grid.left() + (column * cell_w)};
            QColor tint{a.radial_velocity < 0.0f ? CYAN : ORANGE};
            if (!fresh) {
                tint.setAlpha(110);
            }
            painter.setPen(QPen{tint, 2.0});
            painter.drawLine(QPointF{x, grid.top() - 4.0}, QPointF{x, grid.bottom() + 4.0});
        }
        if (m_last_arrival_count > 0u) {
            painter.setPen(DIM);
            const TglArrival& a{m_last_arrivals[0]};
            painter.drawText(QPointF{grid.left() + 4.0, grid.bottom() - 4.0},
                QStringLiteral("last arrival(s): tick %1, %2 of them, first at %3 ms, %4 m/s")
                    .arg(m_last_arrival_tick)
                    .arg(m_last_arrival_count)
                    .arg(a.onset_seconds * 1000.0f, 0, 'f', 2)
                    .arg(a.radial_velocity, 0, 'f', 2));
        }

        painter.setPen(INK);
        painter.drawText(QPointF{8.0, 15.0},
            QStringLiteral("ear %1  at %2 m  %3 bands x %4 bins of %5 ms  %6 arrival(s)")
                .arg(m_index)
                .arg(vec3(m_station.position))
                .arg(m_station.band_count)
                .arg(m_station.bin_count)
                .arg(m_station.bin_seconds * 1000.0f, 0, 'f', 1)
                .arg(m_view.arrival_count));
        const std::uint32_t bands_dropped{std::max(m_station.bands_dropped, m_view.bands_dropped)};
        const std::uint32_t bins_dropped{std::max(m_station.bins_dropped, m_view.bins_dropped)};
        if ((bands_dropped > 0u) || (bins_dropped > 0u) || (m_view.arrivals_dropped > 0u)) {
            // At the top of the grid: the bottom line is the last arrivals', and the two must
            // never be drawn over each other.
            painter.setPen(MAGENTA);
            painter.drawText(QPointF{grid.left() + 4.0, grid.top() + 12.0}, QStringLiteral("%1 band(s), %2 bin(s) dropped").arg(bands_dropped).arg(bins_dropped));
            if (m_view.arrivals_dropped > 0u) {
                painter.drawText(QPointF{grid.left() + 4.0, grid.top() + 12.0 + painter.fontMetrics().height()},
                    QStringLiteral("%1 arrival(s) dropped").arg(m_view.arrivals_dropped));
            }
        }
    }

    // ---- FeelView -------------------------------------------------------------------------------

    FeelView::FeelView(const WormLib::BodySnapshot& body, QWidget* parent) :
        QWidget(parent),
        m_segment_count(body.segment_count),
        m_segment_spacing(body.segment_spacing),
        m_segment_radius(body.segment_radius),
        m_max_joint_torque(body.max_joint_torque)
    {
        // Low enough to squeeze onto a narrow screen: the rows elide at the plan's edge and
        // the chain scales to the width it gets, so nothing is lost when the layout presses.
        setMinimumSize(340, 260);
    }

    void FeelView::showSenses(const WormLib::SensesSnapshot& senses)
    {
        m_senses = senses;
        m_have_senses = true;
        // A narrow window elides the rows. Keep every reading available in the tooltip.
        QStringList contacts;
        for (std::uint32_t index{0u}; index < senses.contact_count; ++index) {
            contacts.append(contactText(senses.contacts[index]));
        }
        // A tooltip already on screen can outlive the snapshot that opened it.
        if (!contacts.isEmpty()) {
            contacts.prepend(QStringLiteral("Contacts at tick %1").arg(senses.tick));
        }
        setToolTip(contacts.join(QLatin1Char{'\n'}));
        update();
    }

    QSize FeelView::sizeHint() const
    {
        // At least the minimum: a hint below it made the layout plan a column the minimum then
        // pushed past the window's edge, and the feel was born clipped.
        return {560, 260};
    }

    double FeelView::drawChain(QPainter& painter) const
    {
        if ((m_segment_count == 0u) || !(m_segment_spacing > 0.0f) || !(m_segment_radius > 0.0f)) {
            return height() - 4.0;
        }
        // From above: forward to the right, the creature's left up the screen, the head brightest.
        // Straight as the rez declares it until the first tick; from then on bent joint by joint
        // as the body's own servos report - the encoder's reading, what each joint did rather
        // than what the gait asked, the one place the panel shows the body it feels. An
        // icosahedron's visible outline is its neon, so the silhouettes wear the worm's green.
        // Leave the worm's fourth contact row above the chain even at the minimum height.
        const double strip_height{std::min(84.0, height() - 192.0)};
        const QRectF strip{8.0, height() - strip_height - 8.0, width() - 16.0, strip_height};
        const double spacing{m_segment_spacing};
        const double radius_m{m_segment_radius};
        const double stub{std::max(0.0, (spacing - (2.0 * radius_m)) / 2.0)};
        const std::uint32_t joints{std::min(m_segment_count - 1u, TGL_SEGMENTS_MAX - 1u)};

        // Each segment's origin and facing in metres, the head at the origin facing +u; the
        // pivots chain them: a segment's tail tip is the next one's nose tip.
        std::array<QPointF, TGL_SEGMENTS_MAX> origin{};
        std::array<QPointF, TGL_SEGMENTS_MAX> facing{};
        facing[0] = QPointF{1.0, 0.0};
        for (std::uint32_t joint{0u}; joint < joints; ++joint) {
            const double angle{m_have_senses ? static_cast<double>(m_senses.joint_angles[joint]) : 0.0};
            const QPointF f{facing[joint]};
            // Positive bends the chain to the creature's left, which is up the screen.
            facing[joint + 1u] = QPointF{(std::cos(angle) * f.x()) + (std::sin(angle) * f.y()), (-std::sin(angle) * f.x()) + (std::cos(angle) * f.y())};
            const QPointF tail_tip{origin[joint] - (f * (spacing / 2.0))};
            origin[joint + 1u] = tail_tip - (facing[joint + 1u] * (spacing / 2.0));
        }

        // Fit whatever shape the body holds into the strip, keeping its proportions.
        double min_u{0.0};
        double max_u{0.0};
        double min_v{0.0};
        double max_v{0.0};
        const double reach{radius_m + stub};
        for (std::uint32_t index{0u}; index < m_segment_count; ++index) {
            min_u = std::min(min_u, origin[index].x() - reach);
            max_u = std::max(max_u, origin[index].x() + reach);
            min_v = std::min(min_v, origin[index].y() - reach);
            max_v = std::max(max_v, origin[index].y() + reach);
        }
        const QRectF room{strip.left(), strip.top() + 14.0, strip.width(), strip.height() - 18.0};
        const double scale{std::min(room.width() / (max_u - min_u), room.height() / (max_v - min_v))};
        const QPointF centre{room.center() - QPointF{((min_u + max_u) / 2.0) * scale, ((min_v + max_v) / 2.0) * scale}};
        const auto at{[&](const QPointF& metres) {
            return centre + (metres * scale);
        }};
        const double radius{radius_m * scale};

        painter.setPen(DIM);
        if (m_have_senses && (joints > 0u)) {
            painter.drawText(QPointF{strip.left(), strip.top() + 9.0}, QStringLiteral("felt: the chain from above, bent as its %1 joint(s) report").arg(joints));
        } else {
            painter.drawText(QPointF{strip.left(), strip.top() + 9.0},
                QStringLiteral("declared: a chain of %1 segment(s), %2 m apart, spike to spike").arg(m_segment_count).arg(spacing, 0, 'f', 2));
        }

        for (std::uint32_t index{0u}; index < m_segment_count; ++index) {
            const bool head{index == 0u};
            const QPointF o{at(origin[index])};
            const QPointF f{facing[index]};
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen{GREEN, head ? 2.0 : 1.0});
            painter.drawEllipse(o, radius, radius);
            // The two joint spikes and their neon stubs along the segment's own axis: consecutive
            // segments' stubs meet tip to tip at the pivot, the nose's and the last tail's stand proud.
            painter.drawLine(o + (f * radius), o + (f * (radius + (stub * scale))));
            painter.drawLine(o - (f * radius), o - (f * (radius + (stub * scale))));
            if (head) {
                // The eye end, said with a dot of ink just inside the nose.
                painter.setBrush(INK);
                painter.setPen(Qt::NoPen);
                painter.drawEllipse(o + (f * (radius * 0.6)) + QPointF{0.0, -radius * 0.3}, 2.0, 2.0);
            }
        }
        return strip.top() - 4.0;
    }

    void FeelView::paintEvent(QPaintEvent* const event)
    {
        (void)event;
        QPainter painter{this};
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), GLASS);
        painter.setPen(INK);
        painter.drawText(QPointF{8.0, 15.0}, QStringLiteral("feel"));
        const double rows_end{drawChain(painter)};
        if (!m_have_senses) {
            painter.setPen(DIM);
            painter.drawText(QPointF{8.0, 34.0}, QStringLiteral("nothing sensed yet"));
            return;
        }
        const WormLib::SensesSnapshot& s{m_senses};
        const double line{15.0};
        double y{34.0};

        // The body from above sits top right; a text row that shares its height stops at its
        // edge rather than writing straight through it (the owner's report, 2026-08-28).
        const QRectF plan{width() - 128.0, 26.0, 120.0, 120.0};
        painter.setPen(DIM);
        painter.drawText(QRectF{plan.left(), 2.0, plan.width(), 22.0}, Qt::AlignCenter, QStringLiteral("body X, Z"));
        const auto write{[this, &painter, &plan, line](const double at_y, const QString& text) {
            const bool beside_plan{at_y > (plan.top() - 4.0) && (at_y - line) < plan.bottom()};
            const int room{static_cast<int>((beside_plan ? plan.left() : width()) - 8.0 - 8.0)};
            painter.drawText(QPointF{8.0, at_y}, painter.fontMetrics().elidedText(text, Qt::ElideRight, room));
        }};

        // No speed line: no animal feels its speed over the ground (Program ABI 12). The worm
        // feels its motion in its inner ear - the specific force and angular velocity below - in
        // its joints and its contacts, and the User at this panel reads the same and no more.
        painter.setPen(DIM);
        {
            // What every servo holds, in radians, and what it holds it with, in newton-metres:
            // the readback the gait has, and the load on it - a servo at its whole torque has
            // stalled, and says so with a bang.
            QString joints{QStringLiteral("joints")};
            QString loads{QStringLiteral("loads ")};
            const std::uint32_t count{std::min(m_segment_count > 0u ? m_segment_count - 1u : 0u, TGL_SEGMENTS_MAX - 1u)};
            for (std::uint32_t joint{0u}; joint < count; ++joint) {
                joints += QStringLiteral("  %1").arg(s.joint_angles[joint], 0, 'f', 2);
                const bool stalled{(m_max_joint_torque > 0.0f) && (std::abs(s.joint_torques[joint]) >= m_max_joint_torque - 1e-4f)};
                loads += QStringLiteral("  %1%2").arg(s.joint_torques[joint], 0, 'f', 1).arg(stalled ? QStringLiteral("!") : QString());
            }
            joints += (count > 0u) ? QStringLiteral(" rad") : QStringLiteral(": none, a body of one segment");
            write(y, joints);
            y += line;
            if (count > 0u) {
                loads += QStringLiteral(" N m  (! = stalled at %1)").arg(m_max_joint_torque, 0, 'f', 1);
                write(y, loads);
                y += line;
            }
        }
        write(y, QStringLiteral("specific force %1 m/s2  |%2|").arg(vec3(s.specific_force)).arg(length3(s.specific_force), 0, 'f', 2));
        y += line;
        write(y, QStringLiteral("angular velocity %1 rad/s").arg(vec3(s.angular_velocity)));
        y += line;
        write(y, QStringLiteral("irradiance %1").arg(s.irradiance, 0, 'f', 3));
        y += line;
        painter.setPen(INK);
        const QString contacts{QStringLiteral("%1 contact(s)").arg(s.contact_count)};
        write(y, contacts);
        if (s.contacts_dropped > 0u) {
            const int left{16 + painter.fontMetrics().horizontalAdvance(contacts)};
            const int room{static_cast<int>(plan.left()) - left - 8};
            QString warning{QStringLiteral("%1 contact(s) dropped").arg(s.contacts_dropped)};
            if (painter.fontMetrics().horizontalAdvance(warning) > room) {
                warning = QStringLiteral("%1 dropped").arg(s.contacts_dropped);
            }
            painter.setPen(MAGENTA);
            painter.drawText(QPointF{static_cast<double>(left), y}, painter.fontMetrics().elidedText(warning, Qt::ElideRight, room));
        }
        y += line;
        painter.setPen(QPen{DIM, 1.0});
        painter.drawRect(plan);
        // Every contact is relative to the head, even one on the last segment. Keep a
        // common scale for both axes and six pixels clear for the markers at the edge.
        constexpr double MARGIN{6.0};
        constexpr double PIXELS_PER_METRE{100.0};
        const double radius{(plan.width() / 2.0) - MARGIN};
        double reach{std::max(static_cast<double>(m_segment_radius), radius / PIXELS_PER_METRE)};
        for (std::uint32_t index{0u}; index < s.contact_count; ++index) {
            const TglContact& contact{s.contacts[index]};
            reach = std::max({reach, std::abs(static_cast<double>(contact.position[0])), std::abs(static_cast<double>(contact.position[2]))});
        }
        const double scale{radius / reach};
        const double head{m_segment_radius * scale};
        painter.drawEllipse(plan.center(), head, head);
        for (std::uint32_t index{0u}; index < s.contact_count; ++index) {
            const TglContact& c{s.contacts[index]};
            const QPointF at{plan.center().x() + (c.position[0] * scale), plan.center().y() + (c.position[2] * scale)};
            painter.setPen(QPen{GREEN, 1.5});
            painter.setBrush(GREEN);
            painter.drawEllipse(at, 3.0, 3.0);
            painter.setPen(DIM);
            if (y < rows_end) {
                write(y, contactText(c));
                y += line;
            }
        }
    }

    // ---- SmellView ------------------------------------------------------------------------------

    SmellView::SmellView(QWidget* parent) :
        QWidget(parent)
    {
        setMinimumSize(340, 150);
    }

    void SmellView::showSenses(const WormLib::SensesSnapshot& senses)
    {
        m_senses = senses;
        m_have_senses = true;
        update();
    }

    QString SmellView::gutText() const
    {
        if (!m_have_senses) {
            return QStringLiteral("gut: nothing sensed yet");
        }
        const WormLib::SensesSnapshot& s{m_senses};
        if (s.pumps == 0u) {
            return QStringLiteral("gut: nothing swallowed since rez");
        }
        return QStringLiteral("gut: %1 this tick   %2 pump(s), %3 swallowed since rez, the last at tick %4")
            .arg(s.intake, 0, 'f', 3)
            .arg(s.pumps)
            .arg(s.intake_total, 0, 'f', 3)
            .arg(s.last_pump_tick);
    }

    QSize SmellView::sizeHint() const
    {
        return {560, 170};
    }

    void SmellView::paintEvent(QPaintEvent* const event)
    {
        (void)event;
        QPainter painter{this};
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), GLASS);
        painter.setPen(INK);
        painter.drawText(QPointF{8.0, 15.0}, QStringLiteral("smell and gut"));
        if (!m_have_senses) {
            painter.setPen(DIM);
            painter.drawText(QPointF{8.0, 34.0}, QStringLiteral("nothing sensed yet"));
            return;
        }
        const WormLib::SensesSnapshot& s{m_senses};

        // The pump: a disc lit for the few ticks after a bite and dark between, so the worm's
        // 3.5 Hz pumping reads as a pulse; the count beside it never misses one, because the
        // seam counted every pump the panel polled past.
        constexpr std::uint64_t PUMP_GLOW_TICKS{4u};
        const bool pumping{(s.pumps > 0u) && (s.tick >= s.last_pump_tick) && ((s.tick - s.last_pump_tick) < PUMP_GLOW_TICKS)};
        const QPointF disc{14.0, 30.0};
        painter.setPen(QPen{pumping ? ORANGE : DIM, 1.5});
        painter.setBrush(pumping ? QBrush{ORANGE} : QBrush{Qt::NoBrush});
        painter.drawEllipse(disc, 5.0, 5.0);
        painter.setBrush(Qt::NoBrush);
        // A gut that reports less than nothing, or no number, is the world breaking its word too.
        const bool gut_lawful{s.intake >= 0.0f};
        painter.setPen(gut_lawful ? DIM : MAGENTA);
        painter.drawText(QPointF{26.0, 34.0}, painter.fontMetrics().elidedText(gutText(), Qt::ElideRight, width() - 34));

        // The two amphids, left then right, each its eight receptor types as bars of the bound
        // fraction from empty to saturated. A reading outside [0, 1] is the world breaking its
        // word: drawn clamped, in magenta, so it is never silently trimmed.
        const double top{50.0};
        const double bottom{height() - 18.0};
        const double gap{12.0};
        const double group_width{(width() - 16.0 - gap) / 2.0};
        for (std::uint32_t amphid{0u}; amphid < TGL_AMPHIDS; ++amphid) {
            const double left{8.0 + (amphid * (group_width + gap))};
            const QRectF box{left, top, group_width, bottom - top};
            painter.setPen(DIM);
            painter.drawText(QPointF{left, top - 4.0}, amphid == 0u ? QStringLiteral("left amphid") : QStringLiteral("right amphid"));
            painter.setPen(QPen{DIM, 1.0});
            painter.drawRect(box);
            const double slot{box.width() / TGL_ODOUR_RECEPTORS};
            for (std::uint32_t receptor{0u}; receptor < TGL_ODOUR_RECEPTORS; ++receptor) {
                const float bound{s.odour[amphid][receptor]};
                const bool lawful{(bound >= 0.0f) && (bound <= 1.0f)};
                const double fill{lawful ? static_cast<double>(bound) : (bound > 1.0f ? 1.0 : 0.0)};
                // An unlawful reading below empty, or no number at all, still shows: a magenta stub at
                // the floor of its slot, never an empty receptor.
                constexpr double UNLAWFUL_STUB{4.0};
                const double bar_height{lawful ? fill * (box.height() - 2.0) : std::max(fill * (box.height() - 2.0), UNLAWFUL_STUB)};
                const QRectF bar{box.left() + (receptor * slot) + 2.0, box.bottom() - 1.0 - bar_height, slot - 4.0, bar_height};
                painter.fillRect(bar, lawful ? GREEN : MAGENTA);
                painter.setPen(DIM);
                painter.drawText(QRectF{box.left() + (receptor * slot), box.bottom() + 1.0, slot, 14.0}, Qt::AlignHCenter | Qt::AlignTop, QString::number(receptor));
            }
        }
    }

    // ---- PanelWindow ----------------------------------------------------------------------------

    PanelWindow::PanelWindow(WormLib::Mailbox& mailbox, const WormLib::BodySnapshot& body, QWidget* parent) :
        QWidget(parent),
        m_mailbox(mailbox),
        m_body(body)
    {
        setObjectName(QStringLiteral("rc_worm_panel"));
        setWindowTitle(QStringLiteral("rc-worm - creature %1").arg(m_body.creature_id));
        // Scoped to this window by its name: the host process owns whatever else Qt draws.
        setStyleSheet(QStringLiteral("QWidget#rc_worm_panel, QWidget#rc_worm_panel QWidget { background-color: #07090d; color: #d6f5ff; }"
                                     "QWidget#rc_worm_panel QGroupBox { border: 1px solid #1f2933; margin-top: 8px; }"
                                     "QWidget#rc_worm_panel QGroupBox::title { color: #22d3ee; subcontrol-origin: margin; left: 8px; }"
                                     "QWidget#rc_worm_panel QSlider::groove:horizontal { height: 4px; background: #1f2933; }"
                                     "QWidget#rc_worm_panel QSlider::handle:horizontal { width: 12px; margin: -6px 0; background: #4ade80; border-radius: 6px; }"
                                     "QWidget#rc_worm_panel QPushButton { border: 1px solid #22d3ee; padding: 3px 10px; }"));
        setFocusPolicy(Qt::StrongFocus);

        auto* const column{new QVBoxLayout{this}};
        m_header = new QLabel{this};
        column->addWidget(m_header);

        auto* const senses{new QHBoxLayout{}};
        auto* const eyes{new QVBoxLayout{}};
        for (std::uint32_t index{0u}; index < m_body.eye_count; ++index) {
            auto* const view{new EyeView{m_body.eyes[index], index, this}};
            m_eyes.append(view);
            eyes->addWidget(view);
        }
        eyes->addStretch(1);
        auto* const ears{new QVBoxLayout{}};
        for (std::uint32_t index{0u}; index < m_body.ear_count; ++index) {
            auto* const view{new EarView{m_body.ears[index], index, this}};
            m_ears.append(view);
            ears->addWidget(view);
        }
        ears->addStretch(1);
        m_feel = new FeelView{m_body, this};
        m_smell = new SmellView{this};
        auto* const feel_and_smell{new QVBoxLayout{}};
        feel_and_smell->addWidget(m_feel, 3);
        feel_and_smell->addWidget(m_smell, 1);
        senses->addLayout(eyes, 2);
        senses->addLayout(ears, 3);
        senses->addLayout(feel_and_smell, 3);
        column->addLayout(senses, 1);

        auto* const controls{new QGroupBox{QStringLiteral("controls  -  W/S forward, A/D turn, Space call, X brake; sliders hold a course"), this}};
        auto* const rows{new QVBoxLayout{controls}};
        const auto slider_row{[this, rows](const QString& name, const int low, QSlider*& slider) {
            auto* const row{new QHBoxLayout{}};
            auto* const label{new QLabel{name, this}};
            label->setMinimumWidth(150);
            slider = new QSlider{Qt::Horizontal, this};
            slider->setRange(low, 100);
            slider->setValue(0);
            slider->setFocusPolicy(Qt::NoFocus);
            row->addWidget(label);
            row->addWidget(slider, 1);
            rows->addLayout(row);
        }};
        slider_row(QStringLiteral("forward  (%1 m/s)").arg(m_body.max_forward_speed, 0, 'f', 2), -100, m_forward);
        slider_row(QStringLiteral("turn  (%1 rad/s, left +)").arg(m_body.max_turn_rate, 0, 'f', 2), -100, m_turn);
        slider_row(QStringLiteral("voice  (%1)").arg(m_body.max_vocalisation_strength, 0, 'f', 2), 0, m_voice);
        m_voice->setValue(100);
        auto* const buttons{new QHBoxLayout{}};
        auto* const call{new QPushButton{QStringLiteral("call  [Space]"), this}};
        call->setFocusPolicy(Qt::NoFocus);
        connect(call, &QPushButton::clicked, this, [this] {
            m_call_pending = true;
        });
        auto* const brake{new QPushButton{QStringLiteral("brake  [X]"), this}};
        brake->setFocusPolicy(Qt::NoFocus);
        connect(brake, &QPushButton::clicked, this, [this] {
            this->brake();
        });
        m_intent_label = new QLabel{this};
        buttons->addWidget(call);
        buttons->addWidget(brake);
        buttons->addWidget(m_intent_label, 1);
        rows->addLayout(buttons);
        column->addWidget(controls);

        m_status = new QLabel{QStringLiteral("senses: none yet   waiting for the first tick"), this};
        column->addWidget(m_status);

        updateHeader();
        m_poll = new QTimer{this};
        m_poll->setTimerType(Qt::PreciseTimer);
        connect(m_poll, &QTimer::timeout, this, &PanelWindow::poll);
        // A little faster than the Grid ticks (31.25 ms), so no tick waits a whole poll for a word.
        m_poll->start(25);
        // The window opens at what its views ask for, bounded by the screen: a fixed size
        // left the rightmost view - the feel, the chain now in it - clipped at its edge.
        const QScreen* const screen{QGuiApplication::primaryScreen()};
        resize(screen != nullptr ? sizeHint().boundedTo(screen->availableGeometry().size()) : sizeHint());
    }

    PanelWindow::~PanelWindow() = default;

    void PanelWindow::stopPolling()
    {
        if (m_poll != nullptr) {
            m_poll->stop();
        }
    }

    void PanelWindow::setPollIntervalMs(const int milliseconds)
    {
        m_poll->start(std::max(1, milliseconds));
    }

    QString PanelWindow::statusText() const
    {
        return m_status->text();
    }

    QString PanelWindow::headerText() const
    {
        return m_header->text();
    }

    QString PanelWindow::gutText() const
    {
        return m_smell->gutText();
    }

    WormLib::Intent PanelWindow::currentIntent() const noexcept
    {
        WormLib::Intent intent{};
        intent.forward_speed = fraction(*m_forward) * m_body.max_forward_speed;
        if (m_forward_held != m_reverse_held) {
            intent.forward_speed = m_forward_held ? m_body.max_forward_speed : -m_body.max_forward_speed;
        }
        intent.turn_rate = fraction(*m_turn) * m_body.max_turn_rate;
        if (m_left_held != m_right_held) {
            intent.turn_rate = m_left_held ? m_body.max_turn_rate : -m_body.max_turn_rate;
        }
        intent.vocalisation = m_call_pending ? fraction(*m_voice) * m_body.max_vocalisation_strength : 0.0f;
        return intent;
    }

    void PanelWindow::updateHeader()
    {
        QString text{QStringLiteral("creature %1   ").arg(m_body.creature_id)};
        if (m_body.segment_count > 0u) {
            text += QStringLiteral("a chain of %1 segment(s), %2 m apart   ").arg(m_body.segment_count).arg(m_body.segment_spacing, 0, 'f', 2);
        }
        text += QStringLiteral("%1 eye(s), %2 ear(s), up to %3 contact(s)   tick %4 ms")
                    .arg(m_body.eye_count)
                    .arg(m_body.ear_count)
                    .arg(m_body.max_contact_count)
                    .arg(m_body.nominal_dt_seconds * 1000.0f, 0, 'f', 2);
        if ((m_body.eyes_dropped > 0u) || (m_body.ears_dropped > 0u)) {
            text += QStringLiteral("   <span style=\"color:#e879f9\">%1 eye(s) and %2 ear(s) dropped at rez</span>").arg(m_body.eyes_dropped).arg(m_body.ears_dropped);
        }
        m_header->setText(text);
    }

    void PanelWindow::poll()
    {
        if (m_mailbox.takeSenses(m_senses, m_seen)) {
            m_silent_polls = 0u;
            // A short list omits declared views. If the array was absent the seam has already
            // counted its entries, so take the larger loss rather than counting them twice.
            const auto drops = [](std::uint32_t declared, std::uint32_t copied, std::uint32_t lost) {
                return std::max(lost, declared - std::min(declared, copied));
            };
            m_senses.eyes_dropped = drops(m_body.eye_count + m_body.eyes_dropped, m_senses.eye_count, m_senses.eyes_dropped);
            m_senses.ears_dropped = drops(m_body.ear_count + m_body.ears_dropped, m_senses.ear_count, m_senses.ears_dropped);
            for (qsizetype index{0}; index < m_eyes.size(); ++index) {
                if (static_cast<std::uint32_t>(index) < m_senses.eye_count) {
                    m_eyes[index]->showView(m_senses.eyes[index]);
                } else {
                    m_eyes[index]->showView(WormLib::EyeSnapshot{});
                }
            }
            for (qsizetype index{0}; index < m_ears.size(); ++index) {
                if (static_cast<std::uint32_t>(index) < m_senses.ear_count) {
                    m_ears[index]->showView(m_senses.ears[index], m_senses.tick);
                } else {
                    m_ears[index]->showView(WormLib::EarSnapshot{}, m_senses.tick);
                }
            }
            m_feel->showSenses(m_senses);
            m_smell->showSenses(m_senses);
        } else if (m_silent_polls < 1000000u) {
            ++m_silent_polls;
        }

        const WormLib::Intent intent{currentIntent()};
        m_mailbox.offerIntent(intent);
        ++m_offered;
        m_call_pending = false;

        m_intent_label->setText(QStringLiteral("asking: forward %1 m/s  turn %2 rad/s  voice %3")
                .arg(intent.forward_speed, 0, 'f', 2)
                .arg(intent.turn_rate, 0, 'f', 2)
                .arg(intent.vocalisation, 0, 'f', 2));
        QString status{QStringLiteral("senses: tick %1, generation %2   intents offered: %3").arg(m_senses.tick).arg(m_seen).arg(m_offered)};
        if ((m_senses.eyes_dropped > 0u) || (m_senses.ears_dropped > 0u)) {
            status += QStringLiteral("   <span style=\"color:#e879f9\">%1 eye(s) and %2 ear(s) dropped this tick</span>")
                          .arg(m_senses.eyes_dropped)
                          .arg(m_senses.ears_dropped);
        }
        if (m_seen == 0u) {
            status += QStringLiteral("   waiting for the first tick");
        } else if (m_silent_polls > 40u) {
            status += QStringLiteral("   <span style=\"color:#e879f9\">the Grid has been silent for %1 polls</span>").arg(m_silent_polls);
        }
        m_status->setText(status);
    }

    void PanelWindow::brake()
    {
        m_forward->setValue(0);
        m_turn->setValue(0);
        releaseKeys();
    }

    void PanelWindow::releaseKeys()
    {
        m_forward_held = false;
        m_reverse_held = false;
        m_left_held = false;
        m_right_held = false;
    }

    bool PanelWindow::event(QEvent* const event)
    {
        // A key released in another window never comes back here. The sliders still hold a course.
        if (event->type() == QEvent::WindowDeactivate) {
            releaseKeys();
        }
        return QWidget::event(event);
    }

    void PanelWindow::closeEvent(QCloseEvent* const event)
    {
        // Closing hides the panel until derez. Its timer would otherwise steer the worm unseen.
        stopPolling();
        brake();
        m_call_pending = false;
        m_mailbox.offerIntent(WormLib::Intent{});
        QWidget::closeEvent(event);
    }

    void PanelWindow::keyPressEvent(QKeyEvent* const event)
    {
        if (event->isAutoRepeat()) {
            event->accept();
            return;
        }
        switch (event->key()) {
        case Qt::Key_W:
            m_forward_held = true;
            break;
        case Qt::Key_S:
            m_reverse_held = true;
            break;
        case Qt::Key_A:
            m_left_held = true;
            break;
        case Qt::Key_D:
            m_right_held = true;
            break;
        case Qt::Key_Space:
            m_call_pending = true;
            break;
        case Qt::Key_X:
            brake();
            break;
        default:
            QWidget::keyPressEvent(event);
            return;
        }
        event->accept();
    }

    void PanelWindow::keyReleaseEvent(QKeyEvent* const event)
    {
        if (event->isAutoRepeat()) {
            event->accept();
            return;
        }
        switch (event->key()) {
        case Qt::Key_W:
            m_forward_held = false;
            break;
        case Qt::Key_S:
            m_reverse_held = false;
            break;
        case Qt::Key_A:
            m_left_held = false;
            break;
        case Qt::Key_D:
            m_right_held = false;
            break;
        default:
            QWidget::keyReleaseEvent(event);
            return;
        }
        event->accept();
    }

} // namespace PanelLib
