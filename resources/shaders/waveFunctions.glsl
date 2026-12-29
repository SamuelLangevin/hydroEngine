#define PI 3.14159
#define e 2.71828

/** Stores the properties of a direcitonal wave */
struct DirectionalWave {
    vec2 direction;
    float waveLength;
    float amplitude;
    float speed;
};

/** Stores the properties of a point wave */
struct PointWave {
    vec2 origin;
    float waveLength;
    float amplitude;
    float speed;
    float dropTime;
};

#define MAX_NUMBER_POINT_WAVES 50
uniform PointWave pointWaves[MAX_NUMBER_POINT_WAVES];
uniform int nbOfPointWaves;

#define MAX_NUMBER_DIRECTIONAL_WAVES 50
uniform DirectionalWave directionalWaves[MAX_NUMBER_POINT_WAVES];
uniform int nbOfDirectionalWaves;

//todo replace magic 5, there could be better measures of speed and attenuation based on studies...
float computePointWaveAttenuation(float advance, vec2 originToVert, float waveAmplitude) {
    float reachedPos = ceil(clamp(PI * advance - length(originToVert), 0.0, 1.0));
    return pow(e, -advance/(waveAmplitude * 5.0)) * reachedPos;
}

/**
 * @param pWave the point wave to compute
 * @param absoluteTime the current time in seconds
 * @param vertexPos
 * returns the wave's contribution to the position of the vertex
 */
vec3 computePointWave(PointWave pWave, float absoluteTime, vec3 vertexPos){
    vec2 originToVert = pWave.origin - vertexPos.xz;
    float advance = pWave.speed * (absoluteTime - pWave.dropTime) /sqrt(pWave.waveLength);
    float attenuation = computePointWaveAttenuation(advance, originToVert, pWave.amplitude);

    vec3 newPos;
    float phase = -length(originToVert)/pWave.waveLength + advance;
    newPos.x = 0.0;
    newPos.y = attenuation * pWave.amplitude * sin(phase);
    newPos.z = 0.0;
    return newPos;
}

/**
 * Used to calculate the normal.
 * @param pWave the point wave to compute the effect
 * @param absoluteTime the current time in seconds
 * @param vertexPos
 * returns the wave's contribution to the binormal of the vertex
 */
vec3 computePointWaveBinormal(PointWave pWave, float absoluteTime, vec3 vertexPos){
    vec2 originToVert = pWave.origin - vertexPos.xz;
    float advance = pWave.speed * (absoluteTime - pWave.dropTime) /sqrt(pWave.waveLength);
    float attenuation = computePointWaveAttenuation(advance, originToVert, pWave.amplitude);
    float phase = -length(originToVert)/pWave.waveLength + advance;
    float phaseXderivate = (vertexPos.x - pWave.origin.x) / (sqrt(pWave.waveLength) * -length(originToVert));

    return vec3( 0.0, phaseXderivate * attenuation * pWave.amplitude * cos(phase), 0.0);
}


/**
 * Used to calculate the normal.
 * @param pWave the point wave to compute the effect
 * @param absoluteTime the current time in seconds
 * @param vertexPos
 * returns the wave's contribution to the tangent of the vertex
 */
vec3 computePointWaveTangent(PointWave pWave, float absoluteTime, vec3 vertexPos){
    vec2 originToVert = pWave.origin - vertexPos.xz;
    float advance = pWave.speed * (absoluteTime - pWave.dropTime) /sqrt(pWave.waveLength);
    float attenuation = computePointWaveAttenuation(advance, originToVert, pWave.amplitude);
    float phase = -length(originToVert)/pWave.waveLength + advance;
    float phaseZderivate = (vertexPos.z - pWave.origin.y) / (sqrt(pWave.waveLength) * -length(originToVert));

    return vec3(0.0, phaseZderivate * attenuation * pWave.amplitude * cos(phase), 0.0);
}


/**
 * @param dWave the directional wave to compute
 * @param absoluteTime the current time in seconds
 * @param vertexPos
 * returns the wave's contribution to the position of the vertex
 */
vec3 computeDirectionalWave(DirectionalWave dWave, float absoluteTime, vec3 vertexPos){
    vec3 newPos;
    float advance = dWave.speed*absoluteTime / sqrt(dWave.waveLength);
    float phase = dot(dWave.direction, vertexPos.xz)/dWave.waveLength - advance;
    newPos.x = -dWave.amplitude * dWave.direction.x * sin(phase);
    newPos.y = dWave.amplitude * cos(phase);
    newPos.z = -dWave.amplitude * dWave.direction.y * sin(phase);
    return newPos;
}

/**
 * Used to calculate the normal.
 * @param dWave the directional wave to compute the effect
 * @param absoluteTime the current time in seconds
 * @param vertexPos
 * returns the wave's contribution to the binormal of the vertex
 */
vec3 computeDirectionalWaveBinormal(DirectionalWave dWave, float absoluteTime, vec3 vertexPos){
    float advance = dWave.speed*absoluteTime / sqrt(dWave.waveLength);
    float phase = dot(dWave.direction, vertexPos.xz)/dWave.waveLength - advance;

    vec3 binormal;
    binormal.x = -dWave.amplitude*dWave.direction.x/dWave.waveLength * cos(phase);
    binormal.y = -dWave.amplitude*dWave.direction.x/dWave.waveLength * sin(phase);
    binormal.z = 0.0;
    return binormal;
}

/**
 * Used to calculate the normal.
 * @param dWave the directional wave to compute the effect
 * @param absoluteTime the current time in seconds
 * @param vertexPos
 * returns the wave's contribution to the tangent of the vertex
 */
vec3 computeDirectionalWaveTangent(DirectionalWave dWave, float absoluteTime, vec3 vertexPos){
    float advance = dWave.speed*absoluteTime / sqrt(dWave.waveLength);
    float phase = dot(dWave.direction, vertexPos.xz)/dWave.waveLength - advance;

    vec3 tangent;
    tangent.x = 0.0;
    tangent.y = -dWave.amplitude*dWave.direction.y/dWave.waveLength * sin(phase);
    tangent.z = -dWave.amplitude*dWave.direction.y/dWave.waveLength * cos(phase);
    return tangent;
}

/**
 * Calculates the resulting position using all the waves.
 * The position is assumed to be in world space.
 */
vec3 computeWavesDisplacement(vec3 position, float time){
    vec3 newPosition = position.xyz;

    for (int i = 0; i < min(nbOfDirectionalWaves, MAX_NUMBER_DIRECTIONAL_WAVES); i++) {
        newPosition += computeDirectionalWave(directionalWaves[i], time, position);
    }
    for (int i = 0; i < min(nbOfPointWaves, MAX_NUMBER_POINT_WAVES); i++) {
        newPosition += computePointWave(pointWaves[i], time, position);
    }

    return newPosition;
}

/**
 * Calculates the resulting binormal using all the waves.
 * The position is assumed to be in world space.
 */
vec3 computeWavesBinormal(vec3 position, float time){
    vec3 binormal = vec3(1.0, 0.0, 0.0);

    for (int i = 0; i < min(nbOfDirectionalWaves, MAX_NUMBER_DIRECTIONAL_WAVES); i++) {
        binormal += computeDirectionalWaveBinormal(directionalWaves[i], time, position);
    }
    for (int i = 0; i < min(nbOfPointWaves, MAX_NUMBER_POINT_WAVES); i++) {
        binormal += computePointWaveBinormal(pointWaves[i], time, position);
    }

    return normalize(binormal);
}

/**
 * Calculates the resulting tangent using all the waves.
 * The position is assumed to be in world space.
 */
vec3 computeWavesTangent(vec3 position, float time){
    vec3 tangent = vec3(0.0, 0.0, 1.0);

    for (int i = 0; i < min(nbOfDirectionalWaves, MAX_NUMBER_DIRECTIONAL_WAVES); i++) {
        tangent += computeDirectionalWaveTangent(directionalWaves[i], time, position);
    }
    for (int i = 0; i < min(nbOfPointWaves, MAX_NUMBER_POINT_WAVES); i++) {
        tangent += computePointWaveTangent(pointWaves[i], time, position);
    }

    return normalize(tangent);
}