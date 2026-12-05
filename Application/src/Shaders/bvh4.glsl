#ifndef BVH
#define BVH

#include "structs.glsl"
#include "benchmark.glsl"

bool intersectAABB(Ray ray, vec3 minAABB, vec3 maxAABB, out float hitDistance)
{
	benchmarkTestAABB();
	vec3 t0 = (minAABB - ray.origin) / ray.direction;
	vec3 t1 = (maxAABB - ray.origin) / ray.direction;
	vec3 tMin = min(t0, t1);
	vec3 tMax = max(t0, t1);

	float nearestT = max(max(tMin.x, tMin.y), tMin.z);
	float farthestT = min(min(tMax.x, tMax.y), tMax.z);

	if(farthestT < nearestT || farthestT < 0.0f) return false;

	hitDistance = nearestT;

	return true;
}

bool intersectTriangle(Ray ray, vec3 v0, vec3 v1, vec3 v2, out vec2 uv, out float hitDistance)
{
	benchmarkTriangleTest();
	vec3 edge1 = v1 - v0;
	vec3 edge2 = v2 - v0;

	vec3 hVector = cross(ray.direction, edge2);
	float det = dot(edge1, hVector);
	if(abs(det) < 1e-8) return false;

	float invDet = 1.0f / det;
	vec3 relativeRayOrigin = ray.origin - v0;
	uv.x = invDet * dot(relativeRayOrigin, hVector);
	if(uv.x < -1e-8 || uv.x - 1.0f > 1e-8) return false;

	vec3 qVector = cross(relativeRayOrigin, edge1);
	uv.y = invDet * dot(ray.direction, qVector);
	if(uv.y < -1e-8 || uv.x + uv.y - 1.0f > 1e-8) return false;

	float t = invDet * dot(edge2, qVector);
	if(t < 1e-8) return false;

	hitDistance = t;
	return true;
}

ChildBVH loadChild(uint nodeIndex, uint childIndex)
{
	uint offset = blasData[1] + 32U * nodeIndex + 8U * childIndex;

	ChildBVH child;
	child.minAABB = vec3
	(
		uintBitsToFloat(blasData[offset]),
		uintBitsToFloat(blasData[offset + 1U]),
		uintBitsToFloat(blasData[offset + 2U])
	);
	child.nodeReference = blasData[offset + 3U];
	child.maxAABB = vec3
	(
		uintBitsToFloat(blasData[offset + 4U]),
		uintBitsToFloat(blasData[offset + 5U]),
		uintBitsToFloat(blasData[offset + 6U])
	);

	return child;
}

TriangleBVH loadTriangle(uint triangleIndex)
{
	uint offset = blasData[3] + 4U * triangleIndex;

	TriangleBVH triangle;
	triangle.indices = uvec3(blasData[offset], blasData[offset + 1U], blasData[offset + 2U]);
	triangle.materialSlot = blasData[offset + 3U];

	return triangle;
}

HitInfo traceRay(Ray ray, RenderObject instance)
{
	HitInfo hitInfo;
	hitInfo.t = 1e9;
	hitInfo.hit = false;

	Ray localRay;
	localRay.origin = (instance.inverseTransform * vec4(ray.origin, 1.0f)).xyz;
	localRay.direction = (instance.inverseTransform * vec4(ray.direction, 0.0f)).xyz;

	float hitDistance = 1e10;
	vec3 instanceMinAABB = instance.aabb.center - instance.aabb.extent;
	vec3 instanceMaxAABB = instance.aabb.center + instance.aabb.extent;
	if(!intersectAABB(localRay, instanceMinAABB, instanceMaxAABB, hitDistance) || hitInfo.t <= hitDistance)
		return hitInfo;

	uint rootNode = blasData[4];
	if(rootNode == INVALID_NODE) return hitInfo;

	uint nodeStack[RAY_TRAVERSAL_STACK_SIZE];
	float nearStack[RAY_TRAVERSAL_STACK_SIZE];

	nodeStack[0] = rootNode;
	nearStack[0] = 0.0001f;
	uint usedStackSize = 1U;

	uint vertexOffset = instance.vertexOffset;

	while(usedStackSize > 0U)
	{
		usedStackSize--;
		uint node = nodeStack[usedStackSize];
		if(nearStack[usedStackSize] >= hitInfo.t) continue;

		if((node & LEAF_NODE) != 0U)
		{
			uint triangleIndex = node & ~LEAF_NODE;
			TriangleBVH triangle = loadTriangle(triangleIndex);
			vec3 v0pos = vertices[vertexOffset + triangle.indices.x].positionUVx.xyz;
			vec3 v1pos = vertices[vertexOffset + triangle.indices.y].positionUVx.xyz;
			vec3 v2pos = vertices[vertexOffset + triangle.indices.z].positionUVx.xyz;

			vec2 barycentricCoordinates;
			if(intersectTriangle(localRay, v0pos, v1pos, v2pos, barycentricCoordinates, hitDistance) && hitDistance < hitInfo.t)
			{
				#ifdef SPONZA
					hitInfo.hit = true;
					hitInfo.t = hitDistance;
					hitInfo.bary = barycentricCoordinates;
					hitInfo.triangleIndex = triangleIndex;
				#else
					hitInfo.hit = true;
					hitInfo.t = hitDistance;

					vec3 localNormal = cross(v1pos - v0pos, v2pos - v0pos);
					if(dot(localNormal, localRay.direction) > 0.0f)
						localNormal = -localNormal;
					localNormal = normalize(localNormal);
					mat3 normalMatrix = transpose(mat3(instance.inverseTransform));
					hitInfo.normal = normalize(normalMatrix * localNormal);

					uint materialID = materialIDs[instance.materialSetID + triangle.materialSlot];
					hitInfo.materialOffset = materialOffsets[materialID] / 3U;
				#endif
			}
			continue;
		}

		uint childNodes[4];
		float childNear[4];
		uint count = 0U;

		for(uint i = 0U; i < 4U; i++)
		{
			ChildBVH child = loadChild(node, i);
			if(child.nodeReference == INVALID_NODE) continue;

			if(!intersectAABB(localRay, child.minAABB, child.maxAABB, hitDistance)) continue;

			uint k = count;
			while(k > 0U && hitDistance > childNear[k - 1U])
			{
				childNear[k] = childNear[k - 1U];
				childNodes[k] = childNodes[k - 1U];
				k--;
			}
			childNear[k] = hitDistance;
			childNodes[k] = child.nodeReference;
			count++;
		}

		if(usedStackSize + count > RAY_TRAVERSAL_STACK_SIZE) return hitInfo;
		for(uint c = 0U; c < count; c++)
		{
			nodeStack[usedStackSize] = childNodes[c];
			nearStack[usedStackSize] = childNear[c];
			usedStackSize++;
		}
	}

	return hitInfo;
}

#endif
