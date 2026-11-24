SurfaceData getSurfaceData
(
	RenderObject instance, uvec3 indices, MaterialData material,
	vec2 barycentricCoordinates, vec3 rayDirection
)
{
	Vertex v0 = vertices[indices.x];
	Vertex v1 = vertices[indices.y];
	Vertex v2 = vertices[indices.z];
	vec2 uv0 = vec2(v0.positionUVx.w, v0.uvyNormal.x);
	vec2 uv1 = vec2(v1.positionUVx.w, v1.uvyNormal.x);
	vec2 uv2 = vec2(v2.positionUVx.w, v2.uvyNormal.x);

	vec3 bary = vec3(1.0f - barycentricCoordinates.x - barycentricCoordinates.y, barycentricCoordinates);
	vec2 uv = bary.x * uv0 + bary.y * uv1 + bary.z * uv2;
	vec3 interpolatedNormal = bary.x * v0.uvyNormal.yzw + bary.y * v1.uvyNormal.yzw + bary.z * v2.uvyNormal.yzw;
	interpolatedNormal = normalize(interpolatedNormal);

	vec3 edge1 = v1.positionUVx.xyz - v0.positionUVx.xyz;
	vec3 edge2 = v2.positionUVx.xyz - v0.positionUVx.xyz;

	vec3 localGeometricNormal = normalize(cross(edge1, edge2));

	SurfaceData surface;
	surface.albedo = texture(textures[nonuniformEXT(material.diffuseTextureID)], uv).rgb;
	surface.roughness = material.roughness;
	surface.emission = material.emissionAndIoR.rgb;
	surface.metallic = material.metallic;

	mat3 normalMatrix = transpose(mat3(instance.inverseTransform));
	surface.geometricNormal = normalize(normalMatrix * localGeometricNormal);
	if(dot(surface.geometricNormal, rayDirection) > 0.0f)
	{
		surface.geometricNormal = -surface.geometricNormal;
		interpolatedNormal = -interpolatedNormal;
	}

	surface.shadingNormal = normalize(normalMatrix * interpolatedNormal);
	if(dot(rayDirection, surface.shadingNormal) >= 0.0f || dot(surface.geometricNormal, surface.shadingNormal) <= 0.0f)
		surface.shadingNormal = surface.geometricNormal;

	vec2 dUV1 = uv1 - uv0;
	vec2 dUV2 = uv2 - uv0;
	float det = dUV1.x * dUV2.y - dUV1.y * dUV2.x;
	if(abs(det) < 1e-8) return surface;

	float invDet = 1.0f / det;
	vec3 localTangent = invDet * (edge1 * dUV2.y - edge2 * dUV1.y);
	vec3 localBitangent = invDet * (edge2 * dUV1.x - edge1 * dUV2.x);

	mat3 linearMatrix = mat3(instance.transform);
	vec3 tangent = linearMatrix * localTangent;

	tangent = tangent - surface.shadingNormal * dot(surface.shadingNormal, tangent);
	float tangentLength = length(tangent);

	if(tangentLength < 1e-8f) return surface;
	tangent /= tangentLength;

	float handedness = (dot(cross(interpolatedNormal, localTangent), localBitangent) < 0.0f) ? -1.0f : 1.0f;
	vec3 bitangent = handedness * cross(surface.shadingNormal, tangent);

	mat3 tbn = mat3(tangent, bitangent, surface.shadingNormal);

	vec3 tangentSpaceNormal = 2.0f * texture(textures[nonuniformEXT(material.normalTextureID)], uv).xyz - 1.0f;
	tangentSpaceNormal = normalize(tangentSpaceNormal);
	surface.shadingNormal = normalize(tbn * tangentSpaceNormal);
	if(dot(rayDirection, surface.shadingNormal) >= 0.0f || dot(surface.geometricNormal, surface.shadingNormal) <= 0.0f)
		surface.shadingNormal = surface.geometricNormal;

	return surface;
}
