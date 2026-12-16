/*****************************************************************************

    CartelMania
	Copyright(C) 2017 Hernán Di Pietro

	This program is free software : you can redistribute it and / or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program.If not, see < http://www.gnu.org/licenses/>.

*****************************************************************************/
#include "stdafx.h"
#include "ShapeTable.h"
#include "debug.h"

using namespace std;
#define PI 3.14159265358979323846f

// Base function catalog
//
// (sin(2*PI*x)+1) / 2        Wave
// sin(PI*x)			      Arch
// (x)                        Linear
// (1-x)					  Inverted Linear
// 

void ShapeTable::Init()
{
	//
	// I18N Warning: Always keep English names stored HERE AS-IS, as they are
	//               referenced in saved XML files (see Banner::Serialize method). I18N must be done
	//               at 'UI level'.
	//

	dprintf(L"Initializing Shape Function Table...\n");

	m_table.push_back(std::make_pair(L"Rectangle", ShapeFunc(
		[](float x) { return 0.0f; }, 
		[](float x) { return 1.0f; })));

	m_table.push_back(std::make_pair(L"Right Pennant", ShapeFunc(
		[](float x) { return x; },
		[](float x) { return 1.0f -x; })));

	m_table.push_back(std::make_pair(L"Left Pennant", ShapeFunc(
		[](float x) { return 1.0f - x; },
		[](float x) { return x; })));

	m_table.push_back(std::make_pair(L"Right Flag", ShapeFunc(
		[](float x) { return 0.75f * x; },
		[](float x) { return 1.0f - 0.75f * x; })));

	m_table.push_back(std::make_pair(L"Left Flag", ShapeFunc(
		[](float x) { return 0.75f * (1.0f - x); },
		[](float x) { return 1.0f - 0.75f * (1.0f - x); })));

	m_table.push_back(std::make_pair(L"Slash Up", ShapeFunc(
		[](float x) { return -0.61f * x; },
		[](float x) { return -0.61f * x; })));

	m_table.push_back(std::make_pair(L"Slash Down", ShapeFunc(
		[](float x) { return 0.61f * x; },
		[](float x) { return 0.61f * x; })));

	m_table.push_back(std::make_pair(L"Taper Up", ShapeFunc(
		[](float x) { return 0.0f; },
		[](float x) {
			// Fit the DOS baseline while keeping the right end nearly level.
			const float t = 1.0f - x;
			return t*t*t*t * (1.0f - 1.2f*x + 2.0f*x*x);
		})));

	m_table.push_back(std::make_pair(L"Taper Down", ShapeFunc(
		[](float x) { return 0.0f; },
		[](float x) {
			// Mirror the Taper Up baseline so the drop is steepest at the right.
			const float t = 1.0f - x;
			return x*x*x*x * (1.0f - 1.2f*t + 2.0f*t*t);
		})));

	// The DOS left edge retains about 38.5% of full height, centered vertically.
	const auto taperLeftInset = [](float x) {
		const float t = 1.0f - x;
		const float curve = x*x*x*x * (1.0f - 1.2f*t + 2.0f*t*t);
		return 0.615f * (1.0f - curve);
	};
	m_table.push_back(std::make_pair(L"Taper Left", ShapeFunc(
		taperLeftInset,
		[taperLeftInset](float x) { return 1.0f - taperLeftInset(x); })));

	m_table.push_back(std::make_pair(L"Taper Right", ShapeFunc(
		[taperLeftInset](float x) { return taperLeftInset(1.0f - x); },
		[taperLeftInset](float x) { return 1.0f - taperLeftInset(1.0f - x); })));

	// Fit the DOS baseline with a symmetric arch, preserving vertical spans.
	const auto archDown = [](float x) {
		const float u = 4.0f * x * (1.0f - x);
		return (140.0f / 596.0f) * u * (1.25f - 0.25f * u);
	};
	m_table.push_back(std::make_pair(L"Arch Down", ShapeFunc(archDown, archDown)));

	const auto archUp = [archDown](float x) { return -archDown(x); };
	m_table.push_back(std::make_pair(L"Arch Up", ShapeFunc(archUp, archUp)));

	// Fit the DOS wave in units of the 627-pixel reference letter height.
	const auto advancingWave = [](float x) {
		const float z = 1.0f - 2.0f*x;
		const float z2 = z*z;
		return z * (1.0f - z2) * (128.0f + 80.0f*z2*z2) / 627.0f;
	};
	m_table.push_back(std::make_pair(L"Advancing Wave", ShapeFunc(advancingWave, advancingWave)));

	const auto recedingWave = [advancingWave](float x) { return -advancingWave(x); };
	m_table.push_back(std::make_pair(L"Receding Wave", ShapeFunc(recedingWave, recedingWave)));

	// Fit the DOS centerline and widen each edge by 35 pixels at the ends.
	const auto ribbonEdge = [](float x, float flare) {
		const float z = 2.0f*x - 1.0f;
		return z * (39.0f + z * (flare - 180.0f*z)) / 387.0f;
	};
	m_table.push_back(std::make_pair(L"Ribbon", ShapeFunc(
		[ribbonEdge](float x) { return ribbonEdge(x, -35.0f); },
		[ribbonEdge](float x) { return ribbonEdge(x, 35.0f); })));

	// The DOS concave shapes grow from 456 pixels at the center to 728 at the ends.
	const auto concaveEdge = [](float x) {
		const float z = 2.0f*x - 1.0f;
		const float z2 = z*z;
		return (272.0f / 456.0f) * z2 * (0.75f + 0.25f*z2);
	};
	m_table.push_back(std::make_pair(L"Concave Up", ShapeFunc(
		[](float) { return 0.0f; }, concaveEdge)));

	m_table.push_back(std::make_pair(L"Concave Down", ShapeFunc(
		[concaveEdge](float x) { return -concaveEdge(x); },
		[](float) { return 0.0f; })));

	// Raise the cap line by 260 pixels at the center of a 461-pixel end height.
	m_table.push_back(std::make_pair(L"Convex Up", ShapeFunc(
		[](float x) {
			const float u = 4.0f*x*(1.0f - x);
			return -u * (296.0f - 36.0f*u) / 461.0f;
		},
		[](float) { return 0.0f; })));

	// The DOS baseline drops 270 pixels at the center from a 451-pixel end height.
	m_table.push_back(std::make_pair(L"Convex Down", ShapeFunc(
		[](float) { return 0.0f; },
		[](float x) {
			const float u = 4.0f*x*(1.0f - x);
			return u * (360.0f - u * (130.0f - 40.0f*u)) / 451.0f;
		})));

	// Each edge expands by 200 DOS pixels from the 321-pixel center span.
	const auto doubleConcaveEdge = [](float x) {
		const float z = 2.0f*x - 1.0f;
		const float z2 = z*z;
		return (200.0f / 321.0f) * z2 * (0.75f + 0.25f*z2);
	};
	m_table.push_back(std::make_pair(L"Double Concave", ShapeFunc(
		[doubleConcaveEdge](float x) { return -doubleConcaveEdge(x); },
		doubleConcaveEdge)));

	// The DOS center extends 132 pixels above and below the 456-pixel end span.
	const auto doubleConvexEdge = [](float x) {
		const float u = 4.0f*x*(1.0f - x);
		return u * (158.0f - 26.0f*u) / 456.0f;
	};
	m_table.push_back(std::make_pair(L"Double Convex", ShapeFunc(
		[doubleConvexEdge](float x) { return -doubleConvexEdge(x); },
		doubleConvexEdge)));

	// The DOS tips meet at y=398 between the center edges at y=26 and y=757.
	const auto eyeInset = [](float x) {
		const float z = 2.0f*x - 1.0f;
		return z*z;
	};
	m_table.push_back(std::make_pair(L"Eye", ShapeFunc(
		[eyeInset](float x) { return (372.0f / 731.0f) * eyeInset(x); },
		[eyeInset](float x) { return (-359.0f / 731.0f) * eyeInset(x); })));

	// The DOS tips rise 360 pixels from left to right. The square root
	// rounds the right end while the left tapers to a sharp point.
	const auto overPaisleyEdge = [](float x, float curve) {
		const float envelope = x * sqrtf(x < 1.0f ? 1.0f - x : 0.0f);
		return (envelope * curve - 360.0f*x) / 400.0f;
	};
	m_table.push_back(std::make_pair(L"Over Paisley", ShapeFunc(
		[overPaisleyEdge](float x) {
			const float z = 2.0f*x - 1.0f;
			return overPaisleyEdge(x, -1493 + z*(633 + z*(-298 + z*(323 + z*(-419 + 49*z)))));
		},
		[overPaisleyEdge](float x) {
			const float z = 2.0f*x - 1.0f;
			return overPaisleyEdge(x, -629 + z*(1082 + z*(-279 + z*(188 + z*(-7 + 243*z))))) - 1.0f;
		})));

	// Rotate the Over Paisley envelope by 180 degrees, keeping glyphs upright.
	const auto& overPaisley = LookupName(L"Over Paisley");
	m_table.push_back(std::make_pair(L"Under Paisley", ShapeFunc(
		[bottom = overPaisley.bottomFunc](float x) { return -bottom(1.0f - x); },
		[top = overPaisley.topFunc](float x) { return -top(1.0f - x); })));

	// Fit the DOS baseline below y=395. The quadratic tail narrows to a
	// point on the left and the square root rounds off the right end.
	const auto teardropRadius = [](float x) {
		const float z = 2.0f*x - 1.0f;
		const float scale = 1068 + z*(149 + z*(267 + z*(-277 + z*(-217 + 738*z))));
		return x*x * sqrtf(x < 1.0f ? 1.0f - x : 0.0f) * scale;
	};
	m_table.push_back(std::make_pair(L"Teardrop", ShapeFunc(
		[teardropRadius](float x) { return (371.0f - 1.035f*teardropRadius(x)) / 730.0f; },
		[teardropRadius](float x) { return (teardropRadius(x) - 359.0f) / 730.0f; })));

	// Fit the DOS centerline and the flare from the 64.8-pixel middle span.
	const auto kinkyRibbonEdge = [](float x, float side) {
		const float z = 2.0f*x - 1.0f;
		const float u = z*z;
		const float bend = z*(36.0f + u*(-201.7f + u*(219.1f - 87.1f*u)));
		const float flare = u*(56.8f + u*(-55.1f + 21.3f*u));
		return (bend + side*flare) / 64.8f;
	};
	m_table.push_back(std::make_pair(L"Kinky Ribbon", ShapeFunc(
		[kinkyRibbonEdge](float x) { return kinkyRibbonEdge(x, -1.0f); },
		[kinkyRibbonEdge](float x) { return kinkyRibbonEdge(x, 1.0f); })));
}
