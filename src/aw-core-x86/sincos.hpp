#pragma once

namespace aw {

void SinCos(float radians, float* outSin, float* outCos);
void SinCos2(float* radians, float* outSin, float* outCos);
void SinCos3(float* radians, float* outSin, float* outCos);
void SinCosMulti(float* radians, float* outSin, float* outCos, unsigned int lastByteOffset);

} // namespace aw
