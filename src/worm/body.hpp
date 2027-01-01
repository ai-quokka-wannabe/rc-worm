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

#pragma once

#include <tgl/tgl_program_abi.h>

#include <cstddef>
#include <cstdint>
#include <vector>

/*!
    The worm's body: one rigid segment of a chain of eight, an icosahedron, near-black mirror
    faces and a green neon tube along every edge. The shape lives in this Program (the Grid
    decides the senses, the Program brings the body - PROGRAM_INTERFACE.md), built once at first
    use from the golden ratio and a fixed orientation, and lent to the Grid through a
    `TglRenderModel` whose arrays point at the body's own storage. It survives the return from
    program_rez so the Grid can take its copy.

    Vanilla C++20, no Qt: a body is arithmetic. docs/BODY.md carries the numbers and the why.
*/
namespace WormLib
{

    /*!
        The circumradius of the icosahedron, metres: the distance from the body's origin to any of
        its twelve vertices. A quarter metre makes the edge 0.263 m and the body about half a metre
        across - a segment the first body's eyes and ears, at z = -0.2 and z = +0.2, sit just inside.
    */
    inline constexpr float BODY_CIRCUMRADIUS{0.25f};

    //! The neon tubes' radius, metres, and how far their centre line stands proud of the edge.
    inline constexpr float NEON_RADIUS{0.008f};
    inline constexpr float NEON_PROUD{0.004f};

    //! Which material each triangle wears: the shell, or the neon.
    inline constexpr std::uint32_t MATERIAL_SHELL{0u};
    inline constexpr std::uint32_t MATERIAL_NEON{1u};

    /*!
        The chain (the owner's ruling, 2026-08-26): a worm is icosahedra joined spike to spike.
        Eight segments, the wire's cap and a worm's worth. The joint is authored here: a neon stub
        runs out of the nose spike, and out of its antipode, to a joint tip that lies exactly on
        the body's axis, JOINT_TIP_REACH from the origin - a circumradius and a stub length. Two
        consecutive segments meet at one such tip, a pivot the chain bends around, so the spacing
        between segments' origins is twice the reach.

        On the axis, deliberately (the owner's report, 2026-08-28): a waist vertex of an
        icosahedron resting on a face sits 0.1876 circumradii above or below the horizontal
        axis, so a stub along the spike's own direction ended 4.7 cm off it and two neighbours'
        tips stood 10.5 cm apart even on a straight chain; and a stub bent to reach the axis
        left the spikes themselves jogging 9.4 cm at every joint. So the body is pitched by the
        waist's 10.8 degrees: both spikes lie on the axis, the stubs run straight along it, and
        the body stands on one spike rather than flat on a face.
    */
    inline constexpr std::uint32_t BODY_SEGMENTS{8u};
    inline constexpr float JOINT_STUB_LENGTH{0.03f};
    inline constexpr float JOINT_TIP_REACH{BODY_CIRCUMRADIUS + JOINT_STUB_LENGTH};
    inline constexpr float SEGMENT_SPACING{2.0f * JOINT_TIP_REACH};

    //! The body's arrays, owned here and lent to the Grid.
    class Body {
    public:
        //! The one body, built on first use - deterministic arithmetic, no randomness, same bytes every time.
        [[nodiscard]] static const Body& theWorm();

        //! Fills a model with pointers into this body's storage. The Grid copies after program_rez returns.
        void lend(TglRenderModel& model) const noexcept;

        [[nodiscard]] const std::vector<float>& positions() const noexcept
        {
            return m_positions;
        }

        [[nodiscard]] const std::vector<TglRenderTriangle>& triangles() const noexcept
        {
            return m_triangles;
        }

        [[nodiscard]] const std::vector<TglRenderMaterial>& materials() const noexcept
        {
            return m_materials;
        }

        [[nodiscard]] std::uint32_t vertexCount() const noexcept
        {
            return static_cast<std::uint32_t>(m_positions.size() / 3u);
        }

        //! The largest |coordinate| over every vertex, metres: what the world's extent rule judges.
        [[nodiscard]] float extent() const noexcept;

        //! The lowest y over every vertex: where the world stands the body, its origin this far above the floor.
        [[nodiscard]] float lowest() const noexcept;

        //! The two joint spikes: the nose vertex and its antipode, as indices into the shell.
        [[nodiscard]] std::uint32_t noseVertex() const noexcept
        {
            return m_nose;
        }

        [[nodiscard]] std::uint32_t tailVertex() const noexcept
        {
            return m_tail;
        }

    private:
        Body();

        std::vector<float> m_positions;
        std::vector<TglRenderTriangle> m_triangles;
        std::vector<TglRenderMaterial> m_materials;
        std::uint32_t m_nose{0u};
        std::uint32_t m_tail{0u};
    };

} // namespace WormLib
