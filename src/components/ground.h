#pragma once

void drawground();

// Renders surrounding lake & second bridge pool water (only when Details [=] are enabled).
// Must be called BEFORE the central reflecting pool stencil pass while the depth buffer is intact.
void drawDetailWater(float animTime);
