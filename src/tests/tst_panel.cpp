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

/*!
    The window, driven on the test's own Qt thread: it draws what the mailbox holds, offers what
    the keys say, latches a call, and never makes the publisher wait. Shapes adopted from the
    owner's claude-chats-browser: a tight bound on the thing that must be fast, a generous
    QTRY_ on the thing that must merely happen, the measured value in every failure message.
*/

#include "../panel/window.hpp"

#include <seam.hpp>

#include <QtCore/QElapsedTimer>
#include <QtCore/QEvent>
#include <QtGui/QFont>
#include <QtGui/QImage>
#include <QtTest/QTest>
#include <QtWidgets/QApplication>
#include <QtWidgets/QSlider>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <limits>
#include <optional>
#include <thread>

namespace
{

    WormLib::BodySnapshot firstBody()
    {
        WormLib::BodySnapshot body{};
        body.creature_id = 256u;
        body.eye_count = 2u;
        body.ear_count = 2u;
        body.max_contact_count = 4u;
        body.max_forward_speed = 1.0f;
        body.max_turn_rate = 1.5707964f;
        body.max_vocalisation_strength = 1.0f;
        body.nominal_dt_seconds = 0.03125f;
        body.segment_count = 8u;
        body.segment_spacing = 0.56f;
        body.segment_radius = 0.25f;
        for (std::uint32_t index{0u}; index < 2u; ++index) {
            WormLib::EyeStation& eye{body.eyes[index]};
            eye.position[2] = index == 0u ? -0.2f : 0.2f;
            eye.directions[2] = index == 0u ? -1.0f : 1.0f;
            eye.acceptance_radians[0] = 0.5235988f;
            eye.sample_count = 1u;
            eye.channels = 1u;
            WormLib::EarStation& ear{body.ears[index]};
            ear.position[2] = index == 0u ? -0.2f : 0.2f;
            const float edges[5]{2000.0f, 4500.0f, 7500.0f, 10500.0f, 13500.0f};
            for (std::uint32_t edge{0u}; edge < 5u; ++edge) {
                ear.band_edges_hz[edge] = edges[edge];
            }
            ear.band_count = 4u;
            ear.bin_count = 64u;
            ear.bin_seconds = 0.001f;
        }
        return body;
    }

    WormLib::SensesSnapshot aTick(const std::uint64_t tick)
    {
        WormLib::SensesSnapshot senses{};
        senses.tick = tick;
        senses.eye_count = 2u;
        senses.ear_count = 2u;
        senses.contact_count = 1u;
        senses.dt_seconds = 0.03125f;
        senses.eyes[0].sample_count = 1u;
        senses.eyes[0].channels = 1u;
        senses.eyes[0].samples[0] = 0.75f;
        senses.eyes[1].sample_count = 1u;
        senses.eyes[1].channels = 1u;
        senses.ears[0].band_count = 4u;
        senses.ears[0].bin_count = 64u;
        senses.ears[0].energy[(1u * WormLib::SEAM_EAR_BINS_MAX) + 7u] = 0.5f;
        senses.ears[0].arrival_count = 1u;
        senses.ears[0].arrivals[0] = TglArrival{.onset_seconds = 0.007f, .radial_velocity = -0.3f, .energy = {0.0f, 0.5f, 0.0f, 0.0f}};
        senses.ears[1].band_count = 4u;
        senses.ears[1].bin_count = 64u;
        senses.contacts[0] = TglContact{
            .position = {0.1f, -0.2f, 0.0f}, .impulse = {0.0f, 0.4f, 0.0f}, .normal = {0.0f, 1.0f, 0.0f}, .depth = 0.0f, .slip = {0.0f, 0.0f, 0.0f}};
        senses.specific_force[1] = 9.81f;
        return senses;
    }

} // namespace

#if defined(__has_feature)
#if __has_feature(thread_sanitizer)
#define RC_WORM_UNDER_TSAN 1
#endif
#endif
#if defined(RC_WORM_UNDER_TSAN)
constexpr double PUBLISH_BOUND_MS{500.0};
#else
constexpr double PUBLISH_BOUND_MS{50.0};
#endif

class PanelTests : public QObject {
    Q_OBJECT

private slots:
    void the_window_draws_the_newest_senses_and_offers_what_the_keys_say()
    {
        WormLib::Mailbox mailbox;
        const WormLib::BodySnapshot body{firstBody()};
        PanelLib::PanelWindow window{mailbox, body};
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        // The header speaks the declaration, the chain now part of it.
        QVERIFY2(window.headerText().contains(QStringLiteral("a chain of 8 segment(s)")), qPrintable(window.headerText()));
        // Said from the first paint, before any poll: a window exposed faster than its timer
        // (Linux under Xvfb) must not read as one that said nothing.
        QVERIFY2(window.statusText().contains(QStringLiteral("waiting for the first tick")), qPrintable(window.statusText()));

        // A tick published from the worm's side: the window takes it on its next poll.
        mailbox.publishSenses(aTick(77u));
        QTRY_COMPARE_WITH_TIMEOUT(window.sensesSeen(), 1u, 5000);
        QVERIFY2(window.statusText().contains(QStringLiteral("tick 77")), qPrintable(window.statusText()));
        // The smell view drew the same tick: a gut that has swallowed nothing says so.
        QVERIFY2(window.gutText().contains(QStringLiteral("nothing swallowed since rez")), qPrintable(window.gutText()));

        // Every poll offers: a silent panel is a panel that stopped polling, not one that said nothing.
        QTRY_VERIFY_WITH_TIMEOUT(mailbox.intentGeneration() >= 3u, 5000);
        std::optional<WormLib::Intent> intent{mailbox.takeIntent()};
        QVERIFY(intent.has_value());
        QCOMPARE(intent->forward_speed, 0.0f);
        QCOMPARE(intent->turn_rate, 0.0f);

        // W held: full forward, at the body's bound. A held: full turn to the left, positive.
        QTest::keyPress(&window, Qt::Key_W);
        QTest::keyPress(&window, Qt::Key_A);
        QCOMPARE(window.currentIntent().forward_speed, body.max_forward_speed);
        QCOMPARE(window.currentIntent().turn_rate, body.max_turn_rate);
        // A take consumes, and QTRY_ evaluates once more after it is satisfied: what was heard
        // sticks, so the re-evaluation reads the same answer.
        WormLib::Intent heard{};
        QTRY_VERIFY_WITH_TIMEOUT(
            [&] {
                if (const std::optional<WormLib::Intent> taken{mailbox.takeIntent()}) {
                    heard = *taken;
                }
                return (heard.forward_speed == body.max_forward_speed) && (heard.turn_rate == body.max_turn_rate);
            }(),
            5000);

        // Released: back to the sliders, which sit at zero - the brake.
        QTest::keyRelease(&window, Qt::Key_W);
        QTest::keyRelease(&window, Qt::Key_A);
        QCOMPARE(window.currentIntent().forward_speed, 0.0f);
        QCOMPARE(window.currentIntent().turn_rate, 0.0f);

        // Space: one call, at the voice slider's strength, latched in the mailbox until taken.
        QTest::keyPress(&window, Qt::Key_Space);
        QCOMPARE(window.currentIntent().vocalisation, body.max_vocalisation_strength);
        WormLib::Intent called{};
        QTRY_VERIFY_WITH_TIMEOUT(
            [&] {
                if (const std::optional<WormLib::Intent> taken{mailbox.takeIntent()}) {
                    called = *taken;
                }
                return called.vocalisation == body.max_vocalisation_strength;
            }(),
            5000);
        // And once only: the polls after it carry no voice.
        QTest::qWait(100);
        const std::optional<WormLib::Intent> quiet{mailbox.takeIntent()};
        QVERIFY(quiet.has_value());
        QCOMPARE(quiet->vocalisation, 0.0f);

        window.stopPolling();
    }

    void changing_window_releases_the_keys_and_keeps_the_course()
    {
        WormLib::Mailbox mailbox;
        const WormLib::BodySnapshot body{firstBody()};
        PanelLib::PanelWindow window{mailbox, body};
        for (QSlider* const slider : window.findChildren<QSlider*>()) {
            if (slider->minimum() < 0) {
                slider->setValue(50);
            }
        }
        QTest::keyPress(&window, Qt::Key_S);
        QTest::keyPress(&window, Qt::Key_D);
        QCOMPARE(window.currentIntent().forward_speed, -body.max_forward_speed);
        QCOMPARE(window.currentIntent().turn_rate, -body.max_turn_rate);

        // The User can release the keys in another window. No key release reaches this one.
        QEvent away{QEvent::WindowDeactivate};
        QApplication::sendEvent(&window, &away);
        QCOMPARE(window.currentIntent().forward_speed, body.max_forward_speed / 2.0f);
        QCOMPARE(window.currentIntent().turn_rate, body.max_turn_rate / 2.0f);
    }

    void closing_the_window_brakes_once_then_falls_silent()
    {
        WormLib::Mailbox mailbox;
        PanelLib::PanelWindow window{mailbox, firstBody()};
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTest::keyPress(&window, Qt::Key_W);
        QTest::keyPress(&window, Qt::Key_D);
        const std::uint64_t before{mailbox.intentGeneration()};
        QTRY_VERIFY_WITH_TIMEOUT(mailbox.intentGeneration() > before, 5000);
        const std::optional<WormLib::Intent> moving{mailbox.takeIntent()};
        QVERIFY(moving.has_value());
        QVERIFY(moving->forward_speed > 0.0f);
        QVERIFY(moving->turn_rate < 0.0f);

        // Let a poll latch a call. Closing may replace the course, but the call is owed once.
        QTest::keyPress(&window, Qt::Key_Space);
        const std::uint64_t before_call{mailbox.intentGeneration()};
        QTRY_VERIFY_WITH_TIMEOUT(mailbox.intentGeneration() > before_call, 5000);
        const std::uint64_t before_close{mailbox.intentGeneration()};
        QVERIFY(window.close());
        QCOMPARE(mailbox.intentGeneration(), before_close + 1u);
        const std::optional<WormLib::Intent> stopped{mailbox.takeIntent()};
        QVERIFY(stopped.has_value());
        QCOMPARE(stopped->forward_speed, 0.0f);
        QCOMPARE(stopped->turn_rate, 0.0f);
        QCOMPARE(stopped->vocalisation, 1.0f);
        QTest::qWait(100);
        QCOMPARE(mailbox.intentGeneration(), before_close + 1u);
        QVERIFY(!mailbox.takeIntent().has_value());
    }

    void a_missing_view_goes_dark_and_is_counted_once_until_it_returns()
    {
        WormLib::Mailbox mailbox;
        PanelLib::PanelWindow window{mailbox, firstBody()};
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const QList<PanelLib::EyeView*> eyes{window.findChildren<PanelLib::EyeView*>()};
        const QList<PanelLib::EarView*> ears{window.findChildren<PanelLib::EarView*>()};
        QCOMPARE(eyes.size(), 2);
        QCOMPARE(ears.size(), 2);
        const QImage first_dark{eyes[0]->grab().toImage()};
        const QImage first_quiet{ears[0]->grab().toImage()};
        const QImage dark{eyes[1]->grab().toImage()};
        const QImage quiet{ears[1]->grab().toImage()};
        const float sample{0.75f};
        const float energy[4u * 64u]{1.0f};
        TglEyeView eye_views[2]{};
        TglEarView ear_views[2]{};
        for (TglEyeView& eye : eye_views) {
            eye.samples = &sample;
            eye.sample_count = 1u;
            eye.channels = 1u;
        }
        for (TglEarView& ear : ear_views) {
            ear.energy = energy;
            ear.band_count = 4u;
            ear.bin_count = 64u;
        }
        TglSenses tick{};
        tick.tick = 40u;
        tick.eyes = eye_views;
        tick.ears = ear_views;
        tick.eye_count = 2u;
        tick.ear_count = 2u;
        WormLib::SensesSnapshot senses{};
        const auto publish = [&] {
            WormLib::snapshotSenses(tick, senses);
            mailbox.publishSenses(senses);
            ++tick.tick;
        };
        publish();
        QTRY_COMPARE_WITH_TIMEOUT(window.sensesSeen(), 1u, 5000);
        const QImage lit{eyes[0]->grab().toImage()};
        const QImage heard{ears[0]->grab().toImage()};
        const QImage second_eye{eyes[1]->grab().toImage()};
        const QImage second_ear{ears[1]->grab().toImage()};
        QVERIFY(second_eye != dark);
        QVERIFY(second_ear != quiet);

        // The views that do arrive must change too. Compare them with the same readings
        // on a full tick below, so neither a frozen view nor a blank one will pass.
        constexpr float DIMMER{0.25f};
        float later[4u * 64u]{};
        later[12] = 1.0f;
        eye_views[0].samples = &DIMMER;
        ear_views[0].energy = later;
        tick.eye_count = 1u;
        tick.ear_count = 1u;
        publish();
        QTRY_COMPARE_WITH_TIMEOUT(window.sensesSeen(), 2u, 5000);
        const QImage dimmed{eyes[0]->grab().toImage()};
        const QImage moved{ears[0]->grab().toImage()};
        QVERIFY(dimmed != lit);
        QVERIFY(moved != heard);
        QCOMPARE(eyes[1]->grab().toImage(), dark);
        QCOMPARE(ears[1]->grab().toImage(), quiet);
        QVERIFY(window.statusText().contains(QStringLiteral("1 eye(s) and 1 ear(s) dropped this tick")));

        // A missing array loses both views. The seam already counted them.
        tick.eyes = nullptr;
        tick.ears = nullptr;
        tick.eye_count = 2u;
        tick.ear_count = 2u;
        publish();
        QTRY_COMPARE_WITH_TIMEOUT(window.sensesSeen(), 3u, 5000);
        QVERIFY(window.statusText().contains(QStringLiteral("2 eye(s) and 2 ear(s) dropped this tick")));
        QCOMPARE(eyes[0]->grab().toImage(), first_dark);
        QCOMPARE(ears[0]->grab().toImage(), first_quiet);
        tick.eyes = eye_views;
        tick.ears = ear_views;
        publish();
        QTRY_COMPARE_WITH_TIMEOUT(window.sensesSeen(), 4u, 5000);
        QVERIFY(!window.statusText().contains(QStringLiteral("dropped this tick")));
        QCOMPARE(eyes[0]->grab().toImage(), dimmed);
        QCOMPARE(ears[0]->grab().toImage(), moved);
        QCOMPARE(eyes[1]->grab().toImage(), second_eye);
        QCOMPARE(ears[1]->grab().toImage(), second_ear);
    }

    void a_short_list_still_counts_the_stations_lost_at_rez()
    {
        TglEyeDesc eyes[6]{};
        TglEarDesc ears[6]{};
        TglCreatureDesc desc{};
        desc.eyes = eyes;
        desc.ears = ears;
        desc.eye_count = 6u;
        desc.ear_count = 6u;
        WormLib::Mailbox mailbox;
        PanelLib::PanelWindow window{mailbox, WormLib::snapshotBody(desc, 0.03125f)};
        QVERIFY(window.headerText().contains(QStringLiteral("2 eye(s) and 2 ear(s) dropped at rez")));

        TglEyeView eye_views[6]{};
        TglEarView ear_views[6]{};
        TglSenses tick{};
        tick.eyes = eye_views;
        tick.ears = ear_views;
        WormLib::SensesSnapshot senses{};
        const auto publish = [&](std::uint32_t eye_count, std::uint32_t ear_count) {
            ++tick.tick;
            tick.eye_count = eye_count;
            tick.ear_count = ear_count;
            WormLib::snapshotSenses(tick, senses);
            mailbox.publishSenses(senses);
        };
        publish(6u, 6u);
        QTRY_COMPARE_WITH_TIMEOUT(window.sensesSeen(), 1u, 5000);
        QVERIFY(window.statusText().contains(QStringLiteral("2 eye(s) and 2 ear(s) dropped this tick")));
        publish(4u, 4u);
        QTRY_COMPARE_WITH_TIMEOUT(window.sensesSeen(), 2u, 5000);
        QVERIFY(window.statusText().contains(QStringLiteral("2 eye(s) and 2 ear(s) dropped this tick")));
        publish(3u, 1u);
        QTRY_COMPARE_WITH_TIMEOUT(window.sensesSeen(), 3u, 5000);
        QVERIFY(window.statusText().contains(QStringLiteral("3 eye(s) and 5 ear(s) dropped this tick")));

        // Empty lists and missing arrays lose the same six stations, counted once each.
        publish(0u, 0u);
        QTRY_COMPARE_WITH_TIMEOUT(window.sensesSeen(), 4u, 5000);
        QVERIFY(window.statusText().contains(QStringLiteral("6 eye(s) and 6 ear(s) dropped this tick")));
        tick.eyes = nullptr;
        tick.ears = nullptr;
        publish(6u, 6u);
        QTRY_COMPARE_WITH_TIMEOUT(window.sensesSeen(), 5u, 5000);
        QVERIFY(window.statusText().contains(QStringLiteral("6 eye(s) and 6 ear(s) dropped this tick")));
    }

    void a_missing_ear_still_ages_its_arrival_column_from_tick_zero()
    {
        WormLib::Mailbox mailbox;
        PanelLib::PanelWindow window{mailbox, firstBody()};
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        PanelLib::EarView* const ear{window.findChild<PanelLib::EarView*>()};
        QVERIFY(ear != nullptr);
        mailbox.publishSenses(aTick(0u));
        QTRY_COMPARE_WITH_TIMEOUT(window.sensesSeen(), 1u, 5000);
        WormLib::SensesSnapshot missing{};
        missing.tick = 1u;
        mailbox.publishSenses(missing);
        QTRY_COMPARE_WITH_TIMEOUT(window.sensesSeen(), 2u, 5000);
        const QImage remembered{ear->grab().toImage()};
        missing.tick = 32u;
        mailbox.publishSenses(missing);
        QTRY_COMPARE_WITH_TIMEOUT(window.sensesSeen(), 3u, 5000);
        QVERIFY(ear->grab().toImage() != remembered);
    }

    void a_hollow_ear_shows_lost_arrivals_as_well_as_missing_bands()
    {
        PanelLib::EarView ear{firstBody().ears[0], 0u};
        const QImage clear{ear.grab().toImage()};
        TglEarView hollow{};
        hollow.band_count = 4u;
        hollow.bin_count = 64u;
        TglSenses tick{};
        tick.ears = &hollow;
        tick.ear_count = 1u;
        WormLib::SensesSnapshot senses{};
        WormLib::snapshotSenses(tick, senses);
        ear.showView(senses.ears[0], 0u);
        const QImage bands_only{ear.grab().toImage()};
        QVERIFY(bands_only != clear);
        hollow.arrival_count = 2u;
        WormLib::snapshotSenses(tick, senses);
        ear.showView(senses.ears[0], 1u);
        QVERIFY(ear.grab().toImage() != bands_only);
    }

    void an_ear_reports_the_larger_drop_for_each_dimension()
    {
        WormLib::EarStation station{firstBody().ears[0]};
        PanelLib::EarView ear{station, 0u};
        const QImage clear{ear.grab().toImage()};
        WormLib::EarSnapshot view{};
        view.bands_dropped = 12u;
        view.bins_dropped = 3u;
        ear.showView(view, 1u);
        const QImage dropped{ear.grab().toImage()};
        QVERIFY(dropped != clear);

        // The same warning, this time with one larger count at rez and one on the tick.
        station.bands_dropped = 12u;
        station.bins_dropped = 1u;
        PanelLib::EarView mixed{station, 0u};
        view.bands_dropped = 1u;
        mixed.showView(view, 1u);
        QCOMPARE(mixed.grab().toImage(), dropped);

        ear.showView(WormLib::EarSnapshot{}, 2u);
        QCOMPARE(ear.grab().toImage(), clear);

        // Check the two axes separately, without a warning from the other axis.
        station.bins_dropped = 0u;
        view.bins_dropped = 0u;
        view.bands_dropped = 12u;
        ear.showView(view, 1u);
        const QImage bands_only{ear.grab().toImage()};
        QVERIFY(bands_only != clear);
        view.bands_dropped = 0u;
        PanelLib::EarView bands_at_rez{station, 0u};
        bands_at_rez.showView(view, 1u);
        QCOMPARE(bands_at_rez.grab().toImage(), bands_only);

        station.bins_dropped = 1u;
        view.bins_dropped = 3u;
        station.bands_dropped = 0u;
        PanelLib::EarView more_now{station, 0u};
        more_now.showView(view, 1u);
        const QImage bins_only{more_now.grab().toImage()};
        QVERIFY(bins_only != clear);
        station.bins_dropped = 3u;
        view.bins_dropped = 1u;
        PanelLib::EarView more_at_rez{station, 0u};
        more_at_rez.showView(view, 1u);
        QCOMPARE(more_at_rez.grab().toImage(), bins_only);
    }

    void an_arrival_on_tick_zero_keeps_its_label()
    {
        PanelLib::EarView ear{firstBody().ears[0], 0u};
        const WormLib::EarSnapshot quiet{};
        ear.showView(quiet, 0u);
        const QImage never{ear.grab().toImage()};
        ear.showView(aTick(0u).ears[0], 0u);
        QVERIFY(ear.grab().toImage() != never);
        // The column has faded. The last arrival's label alone distinguishes the two pictures.
        ear.showView(quiet, 32u);
        QVERIFY(ear.grab().toImage() != never);
    }

    void the_feel_fits_a_tail_and_a_bent_chain_into_the_plan()
    {
        PanelLib::FeelView feel{firstBody()};
        feel.resize(feel.minimumSize());
        WormLib::SensesSnapshot senses{aTick(32u)};
        const int centre_x{feel.width() - 68};
        constexpr int CENTRE_Y{86};
        const auto green{[](const QRgb pixel) {
            return (qAbs(qRed(pixel) - 74) < 40) && (qAbs(qGreen(pixel) - 222) < 40) && (qAbs(qBlue(pixel) - 128) < 40);
        }};
        const auto marker{[&](const QImage& image, const int dx, const int dy) {
            const double ratio{image.devicePixelRatio()};
            return green(image.pixel(qRound((centre_x + dx) * ratio), qRound((CENTRE_Y + dy) * ratio)));
        }};

        // The last segment alone sets the scale. A nearer point halfway to the right
        // must use that same scale, even though no contact reaches as far along X.
        senses.contacts[0].position[0] = 0.0f;
        senses.contacts[0].position[2] = 3.92f;
        feel.showSenses(senses);
        const QImage tail{feel.grab().toImage()};
        QVERIFY(marker(tail, 0, 54));
        QVERIFY(!marker(tail, 0, -54));
        senses.contact_count = 2u;
        senses.contacts[1] = senses.contacts[0];
        senses.contacts[1].position[0] = 1.96f;
        senses.contacts[1].position[2] = 0.0f;
        feel.showSenses(senses);
        const QImage bent{feel.grab().toImage()};
        QVERIFY(marker(bent, 0, 54));
        QVERIFY(marker(bent, 27, 0));
        QVERIFY(!marker(bent, 54, 0));

        // Now X sets the scale. Both points lie on the negative side of their axes.
        senses.contacts[0].position[2] = -1.4f;
        senses.contacts[1].position[0] = -2.8f;
        feel.showSenses(senses);
        const QImage turned{feel.grab().toImage()};
        QVERIFY(marker(turned, 0, -27));
        QVERIFY(marker(turned, -54, 0));

        // Place a marker at each extreme and scan every physical pixel outside the plan.
        senses.contact_count = 4u;
        senses.contacts[0].position[2] = 3.92f;
        senses.contacts[1].position[0] = -3.92f;
        senses.contacts[2] = senses.contacts[1];
        senses.contacts[2].position[0] = 3.92f;
        senses.contacts[3] = senses.contacts[0];
        senses.contacts[3].position[2] = -3.92f;
        feel.showSenses(senses);
        const QImage image{feel.grab().toImage()};
        QVERIFY(marker(image, 0, 54));
        QVERIFY(marker(image, 0, -54));
        QVERIFY(marker(image, 54, 0));
        QVERIFY(marker(image, -54, 0));
        const double ratio{image.devicePixelRatio()};
        const int left{qRound((centre_x - 60) * ratio)};
        const int right{qRound((centre_x + 60) * ratio)};
        const int top{qRound((CENTRE_Y - 60) * ratio)};
        const int bottom{qRound((CENTRE_Y + 60) * ratio)};
        const int end{qRound(160 * ratio)};
        for (int y{0}; y < end; ++y) {
            for (int x{0}; x < image.width(); ++x) {
                if ((x < left) || (x >= right) || (y < top) || (y >= bottom)) {
                    QVERIFY2(!green(image.pixel(x, y)), qPrintable(QStringLiteral("contact outside the plan at %1, %2").arg(x).arg(y)));
                }
            }
        }
    }

    void the_fourth_contact_is_painted_above_the_chain()
    {
        PanelLib::FeelView feel{firstBody()};
        feel.resize(feel.minimumSize());
        QFont font{feel.font()};
        font.setPixelSize(14);
        feel.setFont(font);
        WormLib::SensesSnapshot senses{aTick(32u)};
        senses.contacts[1] = senses.contacts[0];
        senses.contacts[1].position[0] = -0.1f;
        senses.contacts[2] = senses.contacts[0];
        senses.contacts[2].position[2] = 0.2f;
        senses.contact_count = 3u;
        feel.showSenses(senses);
        const QImage three{feel.grab().toImage()};
        senses.contacts[3] = senses.contacts[0];
        senses.contact_count = 4u;
        feel.showSenses(senses);
        const QImage four{feel.grab().toImage()};
        // The final point covers the first. Only the new row can put ink around
        // baseline 169, below the third baseline at 154 and above the chain.
        const double ratio{three.devicePixelRatio()};
        const int top{qRound(156 * ratio)};
        const QRect band{0, top, three.width(), qRound(174 * ratio) - top};
        QVERIFY2(three.copy(band) != four.copy(band), "the fourth contact row is missing");
    }

    void world_normals_change_the_readout_without_rotating_the_body_plan()
    {
        PanelLib::FeelView feel{firstBody()};
        feel.resize(feel.minimumSize());
        WormLib::SensesSnapshot senses{aTick(32u)};
        senses.contact_count = 4u;
        senses.contacts[1] = senses.contacts[0];
        senses.contacts[1].position[0] = -0.1f;
        senses.contacts[2] = senses.contacts[0];
        senses.contacts[2].position[2] = 0.2f;
        senses.contacts[3] = senses.contacts[0];
        senses.contacts[3].normal[1] = 0.0f;
        senses.contacts[3].normal[0] = 1.0f;
        feel.showSenses(senses);
        const QImage right{feel.grab().toImage()};
        const QString first{feel.toolTip()};
        senses.contacts[3].normal[0] = 0.0f;
        senses.contacts[3].normal[2] = -1.0f;
        feel.showSenses(senses);
        const QImage forward{feel.grab().toImage()};
        const double ratio{right.devicePixelRatio()};
        const QRect plan{qRound((feel.width() - 128) * ratio), qRound(26 * ratio), qRound(120 * ratio), qRound(120 * ratio)};
        QCOMPARE(right.copy(plan), forward.copy(plan));
        // The offscreen platform may have only a box for every glyph. Check the exact
        // readout shared by the painted rows and the tooltip, including the fourth contact.
        QCOMPARE(first.count(QLatin1Char{'\n'}), 4);
        QVERIFY(first.startsWith(QStringLiteral("Contacts at tick 32\n")));
        QVERIFY(first.section(QLatin1Char{'\n'}, 4).startsWith(QStringLiteral("world N xyz (1.00, 0.00, 0.00)")));
        QVERIFY(feel.toolTip().section(QLatin1Char{'\n'}, 4).startsWith(QStringLiteral("world N xyz (0.00, 0.00, -1.00)")));
        senses.tick = 33u;
        senses.contact_count = 0u;
        feel.showSenses(senses);
        QVERIFY(feel.toolTip().isEmpty());
        senses.tick = 34u;
        senses.contact_count = 1u;
        feel.showSenses(senses);
        QVERIFY(feel.toolTip().startsWith(QStringLiteral("Contacts at tick 34\n")));
    }

    void a_lost_contact_warning_stays_clear_of_the_plan()
    {
        PanelLib::FeelView feel{firstBody()};
        feel.resize(feel.minimumSize());
        QFont font{feel.font()};
        font.setPixelSize(14);
        feel.setFont(font);
        WormLib::SensesSnapshot senses{};
        feel.showSenses(senses);
        const QImage clear{feel.grab().toImage()};
        senses.contacts_dropped = 2u;
        feel.showSenses(senses);
        const QImage warned{feel.grab().toImage()};
        QVERIFY(warned != clear);
        // Keep the plan and the last four pixels of its gutter unchanged at any scale.
        const int edge{qRound((feel.width() - 132) * clear.devicePixelRatio())};
        const QRect right{edge, 0, clear.width() - edge, clear.height()};
        QCOMPARE(warned.copy(right), clear.copy(right));
    }

    void the_feel_draws_the_declared_chain_before_any_tick()
    {
        // The chain is declared, not sensed: the feel draws it before the first tick ever
        // arrives, and its neon spans the strip - which one body's circle never did.
        const WormLib::BodySnapshot body{firstBody()};
        PanelLib::FeelView feel{body};
        feel.resize(430, 260);
        const QImage drawn{feel.grab().toImage()};

        const auto neon{[](const QRgb pixel) {
            // The worm's green, met tolerantly: antialiasing thins a stroke's edge, never its core.
            return (qAbs(qRed(pixel) - 74) < 40) && (qAbs(qGreen(pixel) - 222) < 40) && (qAbs(qBlue(pixel) - 128) < 40);
        }};
        int leftmost{drawn.width()};
        int rightmost{-1};
        int found{0};
        for (int x{0}; x < drawn.width(); ++x) {
            for (int y{0}; y < drawn.height(); ++y) {
                if (neon(drawn.pixel(x, y))) {
                    leftmost = std::min(leftmost, x);
                    rightmost = std::max(rightmost, x);
                    ++found;
                    break;
                }
            }
        }
        QVERIFY2(found > 0, "no neon anywhere: the declared chain is not drawn");
        QVERIFY2((rightmost - leftmost) > (drawn.width() / 2),
            qPrintable(QStringLiteral("the neon spans %1..%2 of %3 wide: a chain runs further than that").arg(leftmost).arg(rightmost).arg(drawn.width())));
    }

    void the_smell_shows_each_amphids_readings_where_they_are_and_counts_the_pumps()
    {
        // One receptor bound to saturation in the left amphid, the right smelling nothing: the
        // worm's green stands in the left half only. The gut says the seam's count, not a guess.
        WormLib::SensesSnapshot senses{aTick(90u)};
        senses.odour[0][2] = 1.0f;
        senses.intake = 0.5f;
        senses.intake_total = 1.5f;
        senses.pumps = 3u;
        senses.last_pump_tick = 90u;
        PanelLib::SmellView smell;
        QVERIFY2(smell.gutText().contains(QStringLiteral("nothing sensed yet")), qPrintable(smell.gutText()));
        smell.resize(430, 170);
        smell.showSenses(senses);
        QVERIFY2(smell.gutText().contains(QStringLiteral("3 pump(s), 1.500 swallowed since rez, the last at tick 90")), qPrintable(smell.gutText()));
        QVERIFY2(smell.gutText().contains(QStringLiteral("0.500 this tick")), qPrintable(smell.gutText()));

        const QImage drawn{smell.grab().toImage()};
        const auto neon{[](const QRgb pixel) {
            return (qAbs(qRed(pixel) - 74) < 40) && (qAbs(qGreen(pixel) - 222) < 40) && (qAbs(qBlue(pixel) - 128) < 40);
        }};
        int left_half{0};
        int right_half{0};
        for (int x{0}; x < drawn.width(); ++x) {
            for (int y{40}; y < drawn.height(); ++y) {
                if (neon(drawn.pixel(x, y))) {
                    ++(x < (drawn.width() / 2) ? left_half : right_half);
                }
            }
        }
        QVERIFY2(left_half > 100, qPrintable(QStringLiteral("only %1 green pixels in the left amphid: its saturated receptor is not drawn").arg(left_half)));
        QCOMPARE(right_half, 0);
    }

    void a_reading_the_world_had_no_right_to_send_is_never_invisible()
    {
        // Below empty and not a number are the world breaking its word as surely as above full:
        // each is drawn in magenta, never as an empty receptor.
        WormLib::SensesSnapshot senses{aTick(90u)};
        senses.odour[1][0] = -0.2f;
        senses.odour[1][5] = std::numeric_limits<float>::quiet_NaN();
        PanelLib::SmellView smell;
        smell.resize(430, 170);
        smell.showSenses(senses);
        const QImage drawn{smell.grab().toImage()};
        const auto magenta{[](const QRgb pixel) {
            return (qAbs(qRed(pixel) - 232) < 40) && (qAbs(qGreen(pixel) - 121) < 40) && (qAbs(qBlue(pixel) - 249) < 40);
        }};
        int right_half{0};
        for (int x{drawn.width() / 2}; x < drawn.width(); ++x) {
            for (int y{40}; y < drawn.height(); ++y) {
                if (magenta(drawn.pixel(x, y))) {
                    ++right_half;
                }
            }
        }
        QVERIFY2(right_half > 20, qPrintable(QStringLiteral("only %1 magenta pixels for two unlawful readings in the right amphid").arg(right_half)));
    }

    void publishing_never_waits_for_the_window()
    {
        WormLib::Mailbox mailbox;
        const WormLib::BodySnapshot body{firstBody()};
        PanelLib::PanelWindow window{mailbox, body};
        window.setPollIntervalMs(5);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        // The tick's side, on its own thread: two thousand publishes while the window draws.
        std::atomic<qint64> slowest_ns{0};
        std::atomic<bool> done{false};
        std::thread tick{[&] {
            QElapsedTimer stopwatch;
            for (std::uint64_t step{1u}; step <= 2000u; ++step) {
                const WormLib::SensesSnapshot senses{aTick(step)};
                stopwatch.start();
                mailbox.publishSenses(senses);
                const qint64 took{stopwatch.nsecsElapsed()};
                if (took > slowest_ns.load()) {
                    slowest_ns.store(took);
                }
            }
            done.store(true);
        }};
        QTRY_VERIFY_WITH_TIMEOUT(done.load(), 30000);
        tick.join();
        // A publish is one copy under a mutex the window holds only for a copy of its own: a
        // generous bound, because this is a shared runner, and the measured value on failure.
        const double slowest_ms{static_cast<double>(slowest_ns.load()) / 1.0e6};
        // Under ThreadSanitizer every access is instrumented and a copy under a mutex runs
        // several times slower; the bound is what the sanitiser makes reasonable, and the
        // measured value is in the message either way.
        QVERIFY2(slowest_ms < PUBLISH_BOUND_MS, qPrintable(QStringLiteral("the slowest publish took %1 ms").arg(slowest_ms)));
        QTRY_COMPARE_WITH_TIMEOUT(window.sensesSeen(), 2000u, 5000);
        QVERIFY2(window.statusText().contains(QStringLiteral("tick 2000")), qPrintable(window.statusText()));
        window.stopPolling();
    }
};

QTEST_MAIN(PanelTests)

#include "tst_panel.moc"
