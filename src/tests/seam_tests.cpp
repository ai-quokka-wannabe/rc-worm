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
    The seam, deviceless: the mailbox's ordering (latest wins, nothing taken twice, a call latched
    until a tick hears it), the snapshot counting what did not fit, and the worm's silence rule -
    fresh, repeated for PANEL_REPEAT_TICKS, then braked - with the test playing the panel.
*/

#include <body.hpp>
#include <seam.hpp>
#include <worm.hpp>

#include <testing/testing.hpp>

#include <array>
#include <cmath>
#include <cstdint>
#include <thread>
#include <vector>

namespace
{

    //! The first body as the flagship describes it: two eyes of one sample, two ears of 4 x 64.
    struct FirstBody {
        std::array<float, 3> head_direction{0.0f, 0.0f, -1.0f};
        std::array<float, 3> tail_direction{0.0f, 0.0f, 1.0f};
        std::array<float, 1> acceptance{0.5235988f};
        std::array<float, 5> band_edges{2000.0f, 4500.0f, 7500.0f, 10500.0f, 13500.0f};
        std::array<float, 4> absorption{0.0f, 0.0f, 0.0f, 0.0f};
        std::array<TglEyeDesc, 2> eyes{};
        std::array<TglEarDesc, 2> ears{};
        TglCreatureDesc desc{};

        FirstBody()
        {
            eyes[0] = TglEyeDesc{.sample_directions = head_direction.data(),
                .sample_acceptance_angles = acceptance.data(),
                .position = {0.0f, 0.0f, -0.2f},
                .sample_count = 1u,
                .channels = 1u,
                .quantisation_bits = 0u};
            eyes[1] = TglEyeDesc{.sample_directions = tail_direction.data(),
                .sample_acceptance_angles = acceptance.data(),
                .position = {0.0f, 0.0f, 0.2f},
                .sample_count = 1u,
                .channels = 1u,
                .quantisation_bits = 0u};
            for (std::size_t index{0u}; index < 2u; ++index) {
                ears[index] = TglEarDesc{.band_edges_hz = band_edges.data(),
                    .air_absorption_db_per_km = absorption.data(),
                    .position = {0.0f, 0.0f, index == 0u ? -0.2f : 0.2f},
                    .band_count = 4u,
                    .bin_count = 64u,
                    .bin_seconds = 0.001f};
            }
            desc.creature_id = 256u;
            desc.eyes = eyes.data();
            desc.ears = ears.data();
            desc.eye_count = 2u;
            desc.ear_count = 2u;
            desc.max_contact_count = 4u;
            desc.max_forward_speed = 1.0f;
            desc.max_turn_rate = 1.5707964f;
            desc.max_vocalisation_strength = 1.0f;
        }
    };

    //! One tick's senses for that body, with a number in every place a panel would read.
    struct FirstSenses {
        std::array<float, 1> head_sample{0.75f};
        std::array<float, 1> tail_sample{0.25f};
        std::array<float, 4u * 64u> energy_a{};
        std::array<float, 4u * 64u> energy_b{};
        std::array<TglArrival, 2> arrivals{};
        std::array<TglEyeView, 2> eyes{};
        std::array<TglEarView, 2> ears{};
        std::array<TglContact, 2> contacts{};
        TglSenses senses{};

        explicit FirstSenses(const std::uint64_t tick)
        {
            energy_a[(1u * 64u) + 7u] = 0.5f; // band 1, bin 7
            energy_b[(3u * 64u) + 63u] = 2.0f; // band 3, last bin
            arrivals[0] = TglArrival{.onset_seconds = 0.007f, .radial_velocity = -0.3f, .energy = {0.0f, 0.5f, 0.0f, 0.0f}};
            arrivals[1] = TglArrival{.onset_seconds = 0.063f, .radial_velocity = 0.1f, .energy = {0.0f, 0.0f, 0.0f, 2.0f}};
            eyes[0] = TglEyeView{.samples = head_sample.data(), .sample_count = 1u, .channels = 1u};
            eyes[1] = TglEyeView{.samples = tail_sample.data(), .sample_count = 1u, .channels = 1u};
            ears[0] = TglEarView{.energy = energy_a.data(), .arrivals = arrivals.data(), .arrival_count = 1u, .band_count = 4u, .bin_count = 64u, .reserved0 = 0u};
            ears[1] = TglEarView{.energy = energy_b.data(), .arrivals = arrivals.data(), .arrival_count = 2u, .band_count = 4u, .bin_count = 64u, .reserved0 = 0u};
            contacts[0] = TglContact{
                .position = {0.1f, -0.2f, 0.0f}, .impulse = {0.0f, 0.4f, 0.0f}, .normal = {0.0f, 1.0f, 0.0f}, .depth = 0.0f, .slip = {0.0f, 0.0f, 0.0f}};
            contacts[1] = TglContact{
                .position = {-0.1f, -0.2f, 0.05f}, .impulse = {0.0f, 0.3f, 0.0f}, .normal = {0.0f, 1.0f, 0.0f}, .depth = 0.001f, .slip = {0.2f, 0.0f, 0.0f}};
            senses.tick = tick;
            senses.eyes = eyes.data();
            senses.ears = ears.data();
            senses.contacts = contacts.data();
            senses.eye_count = 2u;
            senses.ear_count = 2u;
            senses.contact_count = 2u;
            senses.dt_seconds = 0.03125f;
            senses.specific_force[1] = 9.81f;
            senses.irradiance = 0.125f;
            senses.joint_angles[2] = 0.3f;
            senses.joint_angles[6] = -0.9f;
            senses.joint_torques[2] = -5.0f;
            senses.joint_torques[6] = 1.25f;
            senses.intake = 0.5f;
            // Receptor r of amphid a bound at 0.05 + 0.1r + 0.01a: every slot says which it is.
            for (std::uint32_t amphid{0u}; amphid < TGL_AMPHIDS; ++amphid) {
                for (std::uint32_t receptor{0u}; receptor < TGL_ODOUR_RECEPTORS; ++receptor) {
                    senses.odour[amphid][receptor] = 0.05f + (0.1f * static_cast<float>(receptor)) + (0.01f * static_cast<float>(amphid));
                }
            }
        }
    };

} // namespace

TEST_CASE(a_body_and_a_tick_are_copied_whole_and_nothing_that_did_not_fit_goes_uncounted)
{
    const FirstBody first;
    const WormLib::BodySnapshot body{WormLib::snapshotBody(first.desc, 0.03125f)};
    TEST_CHECK_EQUAL(body.creature_id, 256u);
    TEST_CHECK_EQUAL(body.eye_count, 2u);
    TEST_CHECK_EQUAL(body.ear_count, 2u);
    TEST_CHECK_EQUAL(body.eyes_dropped, 0u);
    TEST_CHECK_EQUAL(body.eyes[0].directions[2], -1.0f);
    TEST_CHECK_EQUAL(body.eyes[1].position[2], 0.2f);
    TEST_CHECK_EQUAL(body.ears[1].band_edges_hz[4], 13500.0f);
    TEST_CHECK_EQUAL(body.ears[0].bin_count, 64u);
    TEST_CHECK_EQUAL(body.max_turn_rate, 1.5707964f);
    TEST_CHECK_EQUAL(body.nominal_dt_seconds, 0.03125f);

    // The chain the worm brings, beside what the Grid gave: the panel draws it from here,
    // and it must be exactly what rez lends the Grid - one declaration, two readers.
    TEST_CHECK_EQUAL(body.segment_count, WormLib::BODY_SEGMENTS);
    TEST_CHECK_EQUAL(body.segment_spacing, WormLib::SEGMENT_SPACING);
    TEST_CHECK_EQUAL(body.segment_radius, WormLib::BODY_CIRCUMRADIUS);

    const FirstSenses tick{1000u};
    WormLib::SensesSnapshot snapshot{};
    WormLib::snapshotSenses(tick.senses, snapshot);
    TEST_CHECK_EQUAL(snapshot.tick, 1000u);
    TEST_CHECK_EQUAL(snapshot.eyes[0].samples[0], 0.75f);
    TEST_CHECK_EQUAL(snapshot.eyes[1].samples[0], 0.25f);
    // Band-major on both sides, the seam's stride on this one.
    TEST_CHECK_EQUAL(snapshot.ears[0].energy[(1u * WormLib::SEAM_EAR_BINS_MAX) + 7u], 0.5f);
    TEST_CHECK_EQUAL(snapshot.ears[1].energy[(3u * WormLib::SEAM_EAR_BINS_MAX) + 63u], 2.0f);
    TEST_CHECK_EQUAL(snapshot.ears[1].arrival_count, 2u);
    TEST_CHECK_EQUAL(snapshot.ears[1].arrivals[1].onset_seconds, 0.063f);
    TEST_CHECK_EQUAL(snapshot.contact_count, 2u);
    TEST_CHECK_EQUAL(snapshot.contacts[1].slip[0], 0.2f);
    TEST_CHECK_EQUAL(snapshot.contacts_dropped, 0u);
    TEST_CHECK_EQUAL(snapshot.specific_force[1], 9.81f);
    TEST_CHECK_EQUAL(snapshot.joint_angles[2], 0.3f);
    TEST_CHECK_EQUAL(snapshot.joint_angles[6], -0.9f);
    TEST_CHECK_EQUAL(snapshot.joint_angles[0], 0.0f);
    TEST_CHECK_EQUAL(snapshot.joint_torques[2], -5.0f);
    TEST_CHECK_EQUAL(snapshot.joint_torques[6], 1.25f);
    TEST_CHECK_EQUAL(snapshot.joint_torques[0], 0.0f);
    // The gut and the nose, as the Grid lent them: every amphid's every receptor in its slot.
    TEST_CHECK_EQUAL(snapshot.intake, 0.5f);
    for (std::uint32_t amphid{0u}; amphid < TGL_AMPHIDS; ++amphid) {
        for (std::uint32_t receptor{0u}; receptor < TGL_ODOUR_RECEPTORS; ++receptor) {
            TEST_CHECK_EQUAL(snapshot.odour[amphid][receptor], 0.05f + (0.1f * static_cast<float>(receptor)) + (0.01f * static_cast<float>(amphid)));
        }
    }

    // A body richer than the seam: nothing is silently trimmed, every drop is counted.
    std::vector<float> many_directions(3u * 300u, 0.0f);
    std::vector<float> many_acceptance(300u, 0.1f);
    std::array<TglEyeDesc, 6> many_eyes{};
    for (TglEyeDesc& eye : many_eyes) {
        eye = TglEyeDesc{.sample_directions = many_directions.data(),
            .sample_acceptance_angles = many_acceptance.data(),
            .position = {0.0f, 0.0f, 0.0f},
            .sample_count = 300u,
            .channels = 3u,
            .quantisation_bits = 4u};
    }
    TglCreatureDesc rich{first.desc};
    rich.eyes = many_eyes.data();
    rich.eye_count = 6u;
    const WormLib::BodySnapshot rich_body{WormLib::snapshotBody(rich, 0.03125f)};
    TEST_CHECK_EQUAL(rich_body.eye_count, WormLib::SEAM_EYES_MAX);
    TEST_CHECK_EQUAL(rich_body.eyes_dropped, 6u - WormLib::SEAM_EYES_MAX);
    TEST_CHECK_EQUAL(rich_body.eyes[0].sample_count, WormLib::SEAM_EYE_SAMPLES_MAX);
    TEST_CHECK_EQUAL(rich_body.eyes[0].samples_dropped, 300u - WormLib::SEAM_EYE_SAMPLES_MAX);

    std::array<TglContact, 40> many_contacts{};
    TglSenses crowded{tick.senses};
    crowded.contacts = many_contacts.data();
    crowded.contact_count = 40u;
    WormLib::snapshotSenses(crowded, snapshot);
    TEST_CHECK_EQUAL(snapshot.contact_count, WormLib::SEAM_CONTACTS_MAX);
    TEST_CHECK_EQUAL(snapshot.contacts_dropped, 40u - WormLib::SEAM_CONTACTS_MAX);
}

TEST_CASE(the_worm_publishes_all_its_senses_together_on_the_latest_delivered_tick)
{
    FirstBody first;
    first.desc.max_joint_angle = 0.9f;
    first.desc.max_joint_torque = 5.0f;
    first.desc.irradiance_sample_count = 64u;
    WormLib::Worm worm{first.desc, 0.03125f};
    TEST_CHECK_EQUAL(worm.body().segment_count, 8u);

    // The host skips tick 8. The panel misses tick 7 and takes its first snapshot after tick 9.
    FirstSenses early{7u};
    early.head_sample[0] = 0.1f;
    early.tail_sample[0] = 0.2f;
    early.energy_a.fill(0.0f);
    early.energy_b.fill(0.0f);
    for (TglEarView& ear : early.ears) {
        ear.arrivals = nullptr;
        ear.arrival_count = 0u;
    }
    for (auto& amphid : early.senses.odour) {
        for (float& reading : amphid) {
            reading = 0.0f;
        }
    }
    early.senses.irradiance = 0.0f;
    early.senses.intake = 0.0f;
    early.senses.contact_count = 0u;
    early.senses.contacts = nullptr;
    TglActions actions{};
    worm.tick(early.senses, actions);

    FirstSenses latest{9u};
    latest.senses.intake = 1.0f / 256.0f;
    for (std::size_t axis{0u}; axis < 3u; ++axis) {
        latest.senses.specific_force[axis] = static_cast<float>(axis + 1u);
        latest.senses.angular_velocity[axis] = -static_cast<float>(axis + 4u);
    }
    for (std::size_t joint{0u}; joint < (WormLib::BODY_SEGMENTS - 1u); ++joint) {
        latest.senses.joint_angles[joint] = static_cast<float>(joint + 1u) / 8.0f;
        latest.senses.joint_torques[joint] = -static_cast<float>(joint + 1u) / 2.0f;
    }
    latest.senses.odour[0][0] = 0.875f;
    actions = TglActions{};
    worm.tick(latest.senses, actions);
    latest.head_sample[0] = 0.0f;
    latest.tail_sample[0] = 0.0f;
    latest.energy_a.fill(0.0f);
    latest.energy_b.fill(0.0f);
    latest.arrivals.fill(TglArrival{});
    latest.contacts[1].slip[0] = 0.0f;

    WormLib::SensesSnapshot seen{};
    std::uint64_t generation{0u};
    TEST_CHECK(worm.mailbox().takeSenses(seen, generation));
    TEST_CHECK_EQUAL(generation, 2u);
    TEST_CHECK_EQUAL(seen.tick, 9u);
    TEST_CHECK_EQUAL(seen.dt_seconds, 0.03125f);
    TEST_CHECK_EQUAL(seen.eye_count, 2u);
    TEST_CHECK_EQUAL(seen.ear_count, 2u);
    for (std::size_t index{0u}; index < 2u; ++index) {
        TEST_CHECK_EQUAL(seen.eyes[index].sample_count, 1u);
        TEST_CHECK_EQUAL(seen.eyes[index].channels, 1u);
        TEST_CHECK_EQUAL(seen.ears[index].band_count, 4u);
        TEST_CHECK_EQUAL(seen.ears[index].bin_count, 64u);
    }
    TEST_CHECK_EQUAL(seen.eyes[0].samples[0], 0.75f);
    TEST_CHECK_EQUAL(seen.eyes[1].samples[0], 0.25f);
    TEST_CHECK_EQUAL(seen.ears[0].energy[WormLib::SEAM_EAR_BINS_MAX + 7u], 0.5f);
    TEST_CHECK_EQUAL(seen.ears[1].energy[(3u * WormLib::SEAM_EAR_BINS_MAX) + 63u], 2.0f);
    TEST_CHECK_EQUAL(seen.ears[0].arrival_count, 1u);
    TEST_CHECK_EQUAL(seen.ears[0].arrivals[0].onset_seconds, 0.007f);
    TEST_CHECK_EQUAL(seen.ears[0].arrivals[0].radial_velocity, -0.3f);
    TEST_CHECK_EQUAL(seen.ears[0].arrivals[0].energy[1], 0.5f);
    TEST_CHECK_EQUAL(seen.ears[1].arrival_count, 2u);
    TEST_CHECK_EQUAL(seen.ears[1].arrivals[0].onset_seconds, 0.007f);
    TEST_CHECK_EQUAL(seen.ears[1].arrivals[0].radial_velocity, -0.3f);
    TEST_CHECK_EQUAL(seen.ears[1].arrivals[0].energy[1], 0.5f);
    TEST_CHECK_EQUAL(seen.ears[1].arrivals[1].onset_seconds, 0.063f);
    TEST_CHECK_EQUAL(seen.ears[1].arrivals[1].radial_velocity, 0.1f);
    TEST_CHECK_EQUAL(seen.ears[1].arrivals[1].energy[3], 2.0f);
    TEST_CHECK_EQUAL(seen.irradiance, 0.125f);
    TEST_CHECK_EQUAL(seen.contact_count, 2u);
    TEST_CHECK_EQUAL(seen.contacts[1].slip[0], 0.2f);
    for (std::size_t axis{0u}; axis < 3u; ++axis) {
        TEST_CHECK_EQUAL(seen.specific_force[axis], latest.senses.specific_force[axis]);
        TEST_CHECK_EQUAL(seen.angular_velocity[axis], latest.senses.angular_velocity[axis]);
    }
    for (std::size_t joint{0u}; joint < (WormLib::BODY_SEGMENTS - 1u); ++joint) {
        TEST_CHECK_EQUAL(seen.joint_angles[joint], latest.senses.joint_angles[joint]);
        TEST_CHECK_EQUAL(seen.joint_torques[joint], latest.senses.joint_torques[joint]);
    }
    TEST_CHECK_EQUAL(seen.intake, 1.0f / 256.0f);
    TEST_CHECK_EQUAL(seen.pumps, 1u);
    TEST_CHECK_EQUAL(seen.last_pump_tick, 9u);
    for (std::size_t amphid{0u}; amphid < TGL_AMPHIDS; ++amphid) {
        for (std::size_t receptor{0u}; receptor < TGL_ODOUR_RECEPTORS; ++receptor) {
            TEST_CHECK_EQUAL(seen.odour[amphid][receptor], latest.senses.odour[amphid][receptor]);
        }
    }
    TEST_CHECK(!worm.mailbox().takeSenses(seen, generation));
}

TEST_CASE(a_view_with_no_array_behind_its_count_is_counted_as_dropped_never_left_stale)
{
    // The worm keeps one snapshot for its whole life, so a view the Grid sent with a count and
    // no array must not leave last tick's samples, energy or arrivals standing in the copy: it
    // is nothing this tick, and what it claimed is counted as dropped.
    const FirstSenses full{1u};
    WormLib::SensesSnapshot snapshot{};
    WormLib::snapshotSenses(full.senses, snapshot);
    TEST_CHECK_EQUAL(snapshot.eyes[0].sample_count, 1u);
    TEST_CHECK_EQUAL(snapshot.ears[1].band_count, 4u);
    TEST_CHECK_EQUAL(snapshot.ears[1].arrival_count, 2u);

    FirstSenses hollow{2u};
    hollow.eyes[0].samples = nullptr;
    hollow.ears[1].energy = nullptr;
    hollow.ears[1].arrivals = nullptr;
    WormLib::snapshotSenses(hollow.senses, snapshot);
    TEST_CHECK_EQUAL(snapshot.tick, 2u);
    TEST_CHECK_EQUAL(snapshot.eyes[0].sample_count, 0u);
    TEST_CHECK_EQUAL(snapshot.eyes[0].samples_dropped, 1u);
    TEST_CHECK_EQUAL(snapshot.eyes[1].sample_count, 1u);
    TEST_CHECK_EQUAL(snapshot.ears[1].band_count, 0u);
    TEST_CHECK_EQUAL(snapshot.ears[1].bands_dropped, 4u);
    TEST_CHECK_EQUAL(snapshot.ears[1].arrival_count, 0u);
    TEST_CHECK_EQUAL(snapshot.ears[1].arrivals_dropped, 2u);
    TEST_CHECK_EQUAL(snapshot.ears[0].band_count, 4u);
    TEST_CHECK_EQUAL(snapshot.ears[0].arrival_count, 1u);
}

TEST_CASE(an_ear_counts_arrivals_beyond_its_capacity_and_clears_the_loss_on_recovery)
{
    FirstSenses tick{1u};
    WormLib::SensesSnapshot snapshot{};
    std::array<TglArrival, TGL_EAR_ARRIVALS_MAX + 1u> arrivals{};
    tick.ears[1].arrivals = arrivals.data();
    tick.ears[1].arrival_count = TGL_EAR_ARRIVALS_MAX + 1u;
    WormLib::snapshotSenses(tick.senses, snapshot);
    TEST_CHECK_EQUAL(snapshot.ears[1].arrival_count, TGL_EAR_ARRIVALS_MAX);
    TEST_CHECK_EQUAL(snapshot.ears[1].arrivals_dropped, 1u);
    tick.ears[1].arrival_count = 1u;
    WormLib::snapshotSenses(tick.senses, snapshot);
    TEST_CHECK_EQUAL(snapshot.ears[1].arrivals_dropped, 0u);
}

TEST_CASE(missing_stations_are_counted_as_dropped_at_rez)
{
    FirstBody first;
    first.desc.eyes = nullptr;
    first.desc.ears = nullptr;
    const WormLib::BodySnapshot body{WormLib::snapshotBody(first.desc, 0.03125f)};
    TEST_CHECK_EQUAL(body.eye_count, 0u);
    TEST_CHECK_EQUAL(body.eyes_dropped, 2u);
    TEST_CHECK_EQUAL(body.ear_count, 0u);
    TEST_CHECK_EQUAL(body.ears_dropped, 2u);
}

TEST_CASE(a_sample_with_no_channels_cannot_show_last_ticks_value)
{
    FirstSenses tick{1u};
    WormLib::SensesSnapshot snapshot{};
    WormLib::snapshotSenses(tick.senses, snapshot);
    TEST_CHECK_EQUAL(snapshot.eyes[0].sample_count, 1u);
    tick.eyes[0].channels = 0u;
    WormLib::snapshotSenses(tick.senses, snapshot);
    TEST_CHECK_EQUAL(snapshot.eyes[0].sample_count, 0u);
    TEST_CHECK_EQUAL(snapshot.eyes[0].samples_dropped, 1u);
}

TEST_CASE(missing_eyes_and_ears_are_counted_as_dropped_on_the_tick)
{
    FirstSenses tick{1u};
    WormLib::SensesSnapshot snapshot{};
    WormLib::snapshotSenses(tick.senses, snapshot);
    tick.senses.eyes = nullptr;
    tick.senses.ears = nullptr;
    WormLib::snapshotSenses(tick.senses, snapshot);
    TEST_CHECK_EQUAL(snapshot.eye_count, 0u);
    TEST_CHECK_EQUAL(snapshot.eyes_dropped, 2u);
    TEST_CHECK_EQUAL(snapshot.ear_count, 0u);
    TEST_CHECK_EQUAL(snapshot.ears_dropped, 2u);
}

TEST_CASE(every_pump_is_counted_even_when_the_panel_sees_only_the_newest_tick)
{
    /*
        A pump lives one tick and the panel takes only the newest snapshot, so a bite the panel
        polled past would be lost. The worm's one snapshot counts them instead: three ticks -
        a pump, nothing, a pump - published and taken once, read as two pumps, a whole bite
        swallowed, the last at the third tick, and nothing swallowed on the tick the panel sees.
    */
    const FirstBody first;
    WormLib::Worm worm{first.desc, 0.03125f};
    TglActions actions{};
    FirstSenses pump{9u};
    worm.tick(pump.senses, actions);
    FirstSenses between{10u};
    between.senses.intake = 0.0f;
    worm.tick(between.senses, actions);
    FirstSenses again{18u};
    worm.tick(again.senses, actions);
    FirstSenses after{19u};
    after.senses.intake = 0.0f;
    worm.tick(after.senses, actions);

    WormLib::SensesSnapshot seen{};
    std::uint64_t generation{0u};
    TEST_CHECK(worm.mailbox().takeSenses(seen, generation));
    TEST_CHECK_EQUAL(seen.tick, 19u);
    TEST_CHECK_EQUAL(seen.intake, 0.0f);
    TEST_CHECK_EQUAL(seen.pumps, 2u);
    TEST_CHECK_EQUAL(seen.intake_total, 1.0);
    TEST_CHECK_EQUAL(seen.last_pump_tick, 18u);
}

TEST_CASE(the_mailbox_hands_over_the_latest_once_and_latches_a_call_until_a_tick_hears_it)
{
    WormLib::Mailbox mailbox;
    WormLib::SensesSnapshot out{};
    std::uint64_t seen{0u};
    TEST_CHECK(!mailbox.takeSenses(out, seen));
    TEST_CHECK_EQUAL(mailbox.sensesGeneration(), 0u);

    WormLib::SensesSnapshot senses{};
    senses.tick = 1u;
    mailbox.publishSenses(senses);
    senses.tick = 2u;
    mailbox.publishSenses(senses);
    TEST_CHECK(mailbox.takeSenses(out, seen));
    TEST_CHECK_EQUAL(out.tick, 2u); // latest wins; tick 1 was never seen and never will be
    TEST_CHECK_EQUAL(out.generation, 2u);
    TEST_CHECK_EQUAL(seen, 2u);
    TEST_CHECK(!mailbox.takeSenses(out, seen)); // nothing newer

    TEST_CHECK(!mailbox.takeIntent().has_value());
    mailbox.offerIntent(WormLib::Intent{.forward_speed = 0.5f, .turn_rate = 0.0f, .vocalisation = 0.0f, .generation = 0u});
    mailbox.offerIntent(WormLib::Intent{.forward_speed = 0.7f, .turn_rate = 0.1f, .vocalisation = 0.0f, .generation = 0u});
    const std::optional<WormLib::Intent> first{mailbox.takeIntent()};
    TEST_CHECK(first.has_value());
    TEST_CHECK_EQUAL(first->forward_speed, 0.7f); // latest wins
    TEST_CHECK_EQUAL(first->generation, 2u);
    TEST_CHECK(!mailbox.takeIntent().has_value()); // taken once

    // A call offered, then overwritten by the panel's next poll before any tick took: latched.
    mailbox.offerIntent(WormLib::Intent{.forward_speed = 0.7f, .turn_rate = 0.0f, .vocalisation = 0.8f, .generation = 0u});
    mailbox.offerIntent(WormLib::Intent{.forward_speed = 0.7f, .turn_rate = 0.0f, .vocalisation = 0.0f, .generation = 0u});
    const std::optional<WormLib::Intent> heard{mailbox.takeIntent()};
    TEST_CHECK(heard.has_value());
    TEST_CHECK_EQUAL(heard->vocalisation, 0.8f);
    // And delivered exactly once: the next offer without a call carries none.
    mailbox.offerIntent(WormLib::Intent{.forward_speed = 0.7f, .turn_rate = 0.0f, .vocalisation = 0.0f, .generation = 0u});
    const std::optional<WormLib::Intent> after{mailbox.takeIntent()};
    TEST_CHECK(after.has_value());
    TEST_CHECK_EQUAL(after->vocalisation, 0.0f);
}

TEST_CASE(the_worm_applies_a_fresh_intent_repeats_it_for_the_budget_and_then_brakes)
{
    const FirstBody first;
    TglCreatureDesc desc{first.desc};
    desc.max_joint_angle = 0.9f;
    desc.max_joint_torque = 5.0f;
    WormLib::Worm worm{desc, 0.03125f};
    TEST_CHECK_EQUAL(worm.eyeCount(), 2u);
    TEST_CHECK_EQUAL(worm.body().max_forward_speed, 1.0f);
    TEST_CHECK_EQUAL(worm.body().max_joint_angle, 0.9f);
    const auto live{[](const TglActions& actions) {
        for (const float target : actions.joint_targets) {
            if (target != 0.0f) {
                return true;
            }
        }
        return false;
    }};
    const auto within_swing{[](const TglActions& actions) {
        for (const float target : actions.joint_targets) {
            if (std::fabs(target) > 0.9f + 1e-6f) {
                return false;
            }
        }
        return true;
    }};
    // Nobody steering: the worm stands, and says so - no velocity ever (a chain has no such
    // actuator), and no servo asked to bend from rest.
    FirstSenses tick{1u};
    TglActions actions{};
    worm.tick(tick.senses, actions);
    TEST_CHECK(worm.lastApplied() == WormLib::Applied::Braked);
    TEST_CHECK_EQUAL(actions.desired_forward_speed, 0.0f);
    TEST_CHECK_EQUAL(actions.desired_turn_rate, 0.0f);
    TEST_CHECK(!live(actions));
    // What it sensed was published for a panel to take.
    WormLib::SensesSnapshot seen_senses{};
    std::uint64_t seen{0u};
    TEST_CHECK(worm.mailbox().takeSenses(seen_senses, seen));
    TEST_CHECK_EQUAL(seen_senses.tick, 1u);
    TEST_CHECK_EQUAL(seen_senses.eyes[0].samples[0], 0.75f);
    // The panel speaks: applied fresh, with the call. The word is not a speed: the wave runs,
    // the servos are asked to bend within the swing, the body bends the turn's way, the
    // velocity actuators stay at zero.
    worm.mailbox().offerIntent(WormLib::Intent{.forward_speed = 0.6f, .turn_rate = -0.2f, .vocalisation = 1.0f, .generation = 0u});
    tick.senses.tick = 2u;
    actions = TglActions{};
    worm.tick(tick.senses, actions);
    TEST_CHECK(worm.lastApplied() == WormLib::Applied::Fresh);
    TEST_CHECK_EQUAL(actions.desired_forward_speed, 0.0f);
    TEST_CHECK_EQUAL(actions.desired_turn_rate, 0.0f);
    TEST_CHECK(live(actions));
    TEST_CHECK(within_swing(actions));
    TEST_CHECK(worm.gait().amplitude() > 0.0f);
    TEST_CHECK(worm.gait().bias() < 0.0f);
    TEST_CHECK_EQUAL(actions.vocalisation_strength, 1.0f);
    TEST_CHECK_EQUAL(worm.repeatBudget(), WormLib::PANEL_REPEAT_TICKS);
    // Silence: the motion repeats for the budget - the wave keeps running - the voice does not.
    float phase_before{worm.gait().phase()};
    for (std::uint32_t repeat{1u}; repeat <= WormLib::PANEL_REPEAT_TICKS; ++repeat) {
        tick.senses.tick = 2u + repeat;
        actions = TglActions{};
        worm.tick(tick.senses, actions);
        TEST_CHECK(worm.lastApplied() == WormLib::Applied::Repeated);
        TEST_CHECK(live(actions));
        TEST_CHECK(within_swing(actions));
        TEST_CHECK(worm.gait().phase() != phase_before);
        phase_before = worm.gait().phase();
        TEST_CHECK_EQUAL(actions.vocalisation_strength, 0.0f);
        TEST_CHECK_EQUAL(worm.repeatBudget(), WormLib::PANEL_REPEAT_TICKS - repeat);
    }
    // Past the budget: the brake - the wave relaxes, a share each tick, rather than snapping.
    const float amplitude_before{worm.gait().amplitude()};
    tick.senses.tick = 100u;
    actions = TglActions{};
    worm.tick(tick.senses, actions);
    TEST_CHECK(worm.lastApplied() == WormLib::Applied::Braked);
    TEST_CHECK(worm.gait().amplitude() < amplitude_before);
    TEST_CHECK(worm.gait().amplitude() > 0.0f);
    TEST_CHECK_EQUAL(worm.ticksSeen(), 2u + WormLib::PANEL_REPEAT_TICKS + 1u);
    // A word breaks the silence and the budget refills; reverse runs the wave the other way.
    phase_before = worm.gait().phase();
    worm.mailbox().offerIntent(WormLib::Intent{.forward_speed = -0.3f, .turn_rate = 0.0f, .vocalisation = 0.0f, .generation = 0u});
    tick.senses.tick = 101u;
    actions = TglActions{};
    worm.tick(tick.senses, actions);
    TEST_CHECK(worm.lastApplied() == WormLib::Applied::Fresh);
    const float phase_after{worm.gait().phase()};
    const float backwards{phase_before - phase_after};
    TEST_CHECK((backwards > 0.0f && backwards < 1.0f) || backwards < -5.0f); // ran back, wrapping once at most
    TEST_CHECK_EQUAL(worm.repeatBudget(), WormLib::PANEL_REPEAT_TICKS);
}

TEST_CASE(a_panel_on_another_thread_never_loses_the_newest_word_and_the_tick_never_waits_for_it)
{
    const FirstBody first;
    WormLib::Worm worm{first.desc, 0.03125f};
    constexpr std::uint32_t OFFERS{2000u};
    // The panel: offers a rising speed as fast as it can, taking senses as it goes.
    std::thread panel{[&worm] {
        WormLib::SensesSnapshot senses{};
        std::uint64_t seen{0u};
        for (std::uint32_t offer{1u}; offer <= OFFERS; ++offer) {
            worm.mailbox().offerIntent(WormLib::Intent{.forward_speed = static_cast<float>(offer) * 0.0001f, .turn_rate = 0.0f, .vocalisation = 0.0f, .generation = 0u});
            (void)worm.mailbox().takeSenses(senses, seen);
        }
    }};
    // The tick, meanwhile: every tick's answer is one of the offers, never older than the last.
    FirstSenses tick{1u};
    float last{0.0f};
    for (std::uint64_t step{1u}; step <= 400u; ++step) {
        tick.senses.tick = step;
        TglActions actions{};
        worm.tick(tick.senses, actions);
        if (worm.lastApplied() == WormLib::Applied::Fresh) {
            TEST_CHECK(actions.desired_forward_speed >= last);
            last = actions.desired_forward_speed;
        }
    }
    panel.join();
    // After the panel's last word, the tick hears exactly it.
    tick.senses.tick = 1000u;
    TglActions actions{};
    worm.tick(tick.senses, actions);
    const std::optional<WormLib::Intent> none{worm.mailbox().takeIntent()};
    TEST_CHECK(!none.has_value());
    TEST_CHECK_EQUAL(worm.mailbox().intentGeneration(), static_cast<std::uint64_t>(OFFERS));
    TEST_CHECK(worm.mailbox().sensesGeneration() >= 401u);
}

int main()
{
    return static_cast<int>(TestingLib::runAll());
}
