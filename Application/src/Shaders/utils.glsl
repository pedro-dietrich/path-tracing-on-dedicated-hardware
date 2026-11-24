#ifndef UTILS
#define UTILS

const float PI = 3.14159265359f;
const float TWO_PI = 6.28318530718f;
const float INV_PI = 0.31830988618f;

const uint RUSSIAN_ROULETTE_MIN_DEPTH = 3U;
const float RUSSIAN_ROULETTE_MAX_TERMINATION = 0.95f;


uint pcgHash(uint inputValue)
{
	uint state = inputValue * 0x2C9277B5U + 0xAC564B05U;
	uint word = ((state >> ((state >> 28U) + 4U)) ^ state) * 0x108EF2D9U;
	return (word >> 22U) ^ word;
}

uint initializeRandomSeed(uint pixelIndex, uint frameIndex)
{
	uint seed = pcgHash(frameIndex ^ 0x9E3779B9U);
	return pcgHash(pixelIndex ^ seed);
}

float randomFloat(inout uint seed)
{
	seed = pcgHash(seed);
	return float(seed >> 8U) * 5.9604644775390625e-8;
}

vec3 cosineWeightedHemisphereSample(inout uint randomState)
{
	float sinThetaSquared = randomFloat(randomState);
	float radius = sqrt(sinThetaSquared);
	float phi = TWO_PI * randomFloat(randomState);

	return vec3(radius * cos(phi), radius * sin(phi), sqrt(1.0f - sinThetaSquared));
}

bool russianRoulette(uint rayRecursionDepth, inout vec3 throughput, inout uint randomState)
{
	if(rayRecursionDepth < RUSSIAN_ROULETTE_MIN_DEPTH)
		return false;

	float importance = max(throughput.r, max(throughput.g, throughput.b));
	float terminationProbability = clamp(1.0f - importance, 0.0f, RUSSIAN_ROULETTE_MAX_TERMINATION);
	if(randomFloat(randomState) < terminationProbability)
		return true;

	throughput /= (1.0f - terminationProbability);

	return false;
}

void reinhardToneMapping(inout vec3 color)
{
	color /= vec3(1.0f) + color;
}

#endif
