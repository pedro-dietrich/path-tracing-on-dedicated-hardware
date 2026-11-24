#ifndef BRDF
#define BRDF

const vec3 DIELETRIC_F0 = vec3(0.04f);
const vec3 PERCEIVED_LUMINANCE = vec3(0.2126f, 0.7152f, 0.0722f);


float specularReflectionProbability(vec3 diffuseColor, vec3 f0)
{
	float specularStrength = dot(f0, PERCEIVED_LUMINANCE);
	float diffuseStrength = dot(diffuseColor * (vec3(1.0f) - f0), PERCEIVED_LUMINANCE);

	float totalStrength = specularStrength + diffuseStrength;
	return specularStrength / totalStrength;
}

vec3 localNormalToWorldNormal(vec3 localNormal, vec3 worldNormal)
{
	vec3 tangent = normalize
	(
		(abs(worldNormal.z) < 0.999f)
		? cross(vec3(0.0f, 0.0f, 1.0f), worldNormal)
		: cross(vec3(0.0f, 1.0f, 0.0f), worldNormal)
	);
	vec3 bitangent = cross(worldNormal, tangent);
	return normalize(tangent * localNormal.x + bitangent * localNormal.y + worldNormal * localNormal.z);
}

vec3 sampleMicrofacetNormalGGX(vec3 surfaceNormal, float alphaSquared, inout uint randomState)
{
	float x = randomFloat(randomState);
	float cosThetaSquared = (1.0f - x) / (x * (alphaSquared - 1.0f) + 1.0f);
	float cosTheta = sqrt(cosThetaSquared);
	float sinTheta = sqrt(max(0.0f, 1.0f - cosThetaSquared));
	float phi = TWO_PI * randomFloat(randomState);

	vec3 localMicrofacetNormal = vec3(sinTheta * cos(phi), sinTheta * sin(phi), cosTheta);
	return localNormalToWorldNormal(localMicrofacetNormal, surfaceNormal);
}

float normalDistribuitionFunctionGGX(float alphaSquared, float normalDotHalf)
{
	float d = normalDotHalf * normalDotHalf * (alphaSquared - 1.0f) + 1.0f;
	return alphaSquared / (PI * d * d);
}

vec3 fresnelSchlick(vec3 albedo, float metallic, vec3 f0, float inDotHalf)
{
	float x = 1.0f - inDotHalf;
	float xSquared = x * x;

	return f0 + (vec3(1.0f) - f0) * (xSquared * xSquared * x);
}

float geometryFactorSchlickGGX(float halfAlpha, float normalDotRayDirection)
{
	return normalDotRayDirection / (normalDotRayDirection * (1.0f - halfAlpha) + halfAlpha);
}

float geometrySchlickGGX(float halfAlpha, float normalDotIn, float normalDotOut)
{
	return geometryFactorSchlickGGX(halfAlpha, normalDotIn) * geometryFactorSchlickGGX(halfAlpha, normalDotOut);
}

SampleData sampleBRDF
(
	vec3 incomingRayDirection, vec3 normalDirection, inout uint randomState,
	vec3 albedo, float roughness, float metallic
)
{
	SampleData result;
	result.valid = false;

	vec3 diffuseColor = (1.0f - metallic) * albedo;
	vec3 f0 = max(vec3(1e-7), mix(DIELETRIC_F0, albedo, metallic));

	float specularProbability = specularReflectionProbability(diffuseColor, f0);

	float alpha = clamp(roughness * roughness, 0.0004f, 1.0f);
	float alphaSquared = alpha * alpha;

	vec3 outgoingRayDirection;
	if(randomFloat(randomState) < specularProbability)
	{
		vec3 microfacetNormal = sampleMicrofacetNormalGGX(normalDirection, alphaSquared, randomState);
		outgoingRayDirection = reflect(-incomingRayDirection, microfacetNormal);
	}
	else
	{
		vec3 localDiffuseBounceDirection = cosineWeightedHemisphereSample(randomState);
		outgoingRayDirection = localNormalToWorldNormal(localDiffuseBounceDirection, normalDirection);
	}

	float normalDotOut = dot(normalDirection, outgoingRayDirection);
	if(normalDotOut <= 0.0f)
		return result;

	float normalDotIn = dot(normalDirection, incomingRayDirection);
	vec3 halfVector = normalize(incomingRayDirection + outgoingRayDirection);
	float normalDotHalf = dot(normalDirection, halfVector);
	float inDotHalf = dot(incomingRayDirection, halfVector);

	float normalDistribution = normalDistribuitionFunctionGGX(alphaSquared, normalDotHalf);

	float diffusePDF = normalDotOut * INV_PI;
	float specularPDF = (normalDotHalf * normalDistribution) / (4.0f * inDotHalf);
	float brdfPDF = specularProbability * specularPDF + (1.0f - specularProbability) * diffusePDF;

	vec3 fresnelTerm = fresnelSchlick(albedo, metallic, f0, inDotHalf);
	float geometryTerm = geometrySchlickGGX(0.5f * alpha, normalDotIn, normalDotOut);

	vec3 specularBRDF = (normalDistribution * fresnelTerm * geometryTerm) / (4.0f * normalDotIn * normalDotOut);
	vec3 diffuseBRDF = diffuseColor * (vec3(1.0f) - fresnelTerm) * INV_PI;

	vec3 brdf = specularBRDF + diffuseBRDF;

	result.valid = true;
	result.weight = brdf * normalDotOut / brdfPDF;
	result.newRayDirection = outgoingRayDirection;
	return result;
}

#endif
