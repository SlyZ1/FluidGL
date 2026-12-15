#include "eulerSolverGPU.hpp"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/norm.hpp>
#include "helpers/utils.hpp"

using namespace glm; 
using namespace std;

void EulerSolverGPU::deleteBuffers(){
    ShaderProgram::deleteBuffer(m_velXBuffer); ShaderProgram::deleteBuffer(m_velYBuffer); ShaderProgram::deleteBuffer(m_velZBuffer);
    ShaderProgram::deleteBuffer(m_oldVelXBuffer); ShaderProgram::deleteBuffer(m_oldVelYBuffer); ShaderProgram::deleteBuffer(m_oldVelZBuffer);
    ShaderProgram::deleteBuffer(m_oldPosBuffer); ShaderProgram::deleteBuffer(m_tempVelBuffer); ShaderProgram::deleteBuffer(m_uBuffer);

    ShaderProgram::deleteBuffer(m_zeroBuffer);

    for (GLuint buffer : m_zBuffers) ShaderProgram::deleteBuffer(buffer);
    for (GLuint buffer : m_rBuffers) ShaderProgram::deleteBuffer(buffer);
    m_zBuffers.clear();
    m_rBuffers.clear();

    ShaderProgram::deleteBuffer(m_minusDivBuffer); ShaderProgram::deleteBuffer(m_pressureBuffer);
    ShaderProgram::deleteBuffer(m_divergenceBuffer); ShaderProgram::deleteBuffer(m_isAirBuffer);
    for (GLuint buffer : m_coarseIsAirBuffers) ShaderProgram::deleteBuffer(buffer);
    m_coarseIsAirBuffers.clear();

    ShaderProgram::deleteBuffer(m_densityBuffer);
    ShaderProgram::deleteBuffer(m_oldDensityBuffer);
    ShaderProgram::deleteTexture(m_densityTexture);

    ShaderProgram::deleteBuffer(m_temperatureBuffer);
    ShaderProgram::deleteBuffer(m_oldTemperatureBuffer);
    ShaderProgram::deleteTexture(m_temperatureTexture);

    ShaderProgram::deleteBuffer(m_vorticityBuffer);
    ShaderProgram::deleteBuffer(m_vorticityForceBuffer);

    m_allocatedSSBOData = 0;
    m_allocatedTextureData = 0;
}

void EulerSolverGPU::createBuffers(){
    deleteBuffers();

    m_allocatedSSBOData = 0;
    m_allocatedTextureData = 0;

    std::shared_ptr<FluidInitializer> initializer = m_config->getInitializer();
    
    m_stats->setCounter(m_numCellsStatIndex, m_config->getNumCells());

    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_velXBuffer, (m_config->getGridX() + 1) * m_config->getGridY() * m_config->getGridZ(), 0.0f);
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_oldVelXBuffer, (m_config->getGridX() + 1) * m_config->getGridY() * m_config->getGridZ(), 0.0f);

    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_velYBuffer, m_config->getGridX() * (m_config->getGridY() + 1) * m_config->getGridZ(), 0.0f);
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_oldVelYBuffer, m_config->getGridX() * (m_config->getGridY() + 1) * m_config->getGridZ(), 0.0f);

    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_velZBuffer, m_config->getGridX() * m_config->getGridY() * (m_config->getGridZ() + 1), 0.0f);
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_oldVelZBuffer, m_config->getGridX() * m_config->getGridY() * (m_config->getGridZ() + 1), 0.0f);

    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_tempVelBuffer, (m_config->getGridX() + 1) * (m_config->getGridY() + 1) * (m_config->getGridZ() + 1), 0.0f);
    m_allocatedSSBOData += ShaderProgram::genSSBO<vec4>(m_oldPosBuffer, (m_config->getGridX() + 1) * (m_config->getGridY() + 1) * (m_config->getGridZ() + 1), vec4(0.0f));
    m_allocatedSSBOData += ShaderProgram::genSSBO<vec4>(m_uBuffer, (m_config->getGridX() + 1) * (m_config->getGridY() + 1) * (m_config->getGridZ() + 1), vec4(0.0f));

    m_allocatedSSBOData += ShaderProgram::genSSBO<uint>(m_isAirBuffer, m_config->getNumCells(), 0);
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_zeroBuffer, m_config->getNumCells(), 0.0f);

    ivec3 dim = m_config->getGridDim();
    bool genBuffers = true;
    while (genBuffers) {
        genBuffers = min({dim.x, dim.y, dim.z}) > 4;
        GLuint zBuffer = 0;
        GLuint rBuffer = 0;
        GLuint isAirBuffer = 0;
        int n = dim.x * dim.y * dim.z;
        m_allocatedSSBOData += ShaderProgram::genSSBO<float>(zBuffer, n, 0.0f);
        m_allocatedSSBOData += ShaderProgram::genSSBO<float>(rBuffer, n, 0.0f);
        m_allocatedSSBOData += ShaderProgram::genSSBO<uint>(isAirBuffer, n, 0);
        m_zBuffers.push_back(zBuffer);
        m_rBuffers.push_back(rBuffer);
        m_coarseIsAirBuffers.push_back(isAirBuffer);

        dim = (dim + 1) / 2;
    }
    
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_minusDivBuffer, m_config->getNumCells(), 0.0f);
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_pressureBuffer, m_config->getNumCells(), 0.0f);
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_divergenceBuffer, m_config->getNumCells(), 0.0f);

    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_densityBuffer, m_config->getNumCells(), 0.0f);
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_oldDensityBuffer, m_config->getNumCells(), 0.0f);
    m_allocatedTextureData += ShaderProgram::genTexture(m_densityTexture, m_config->getGridDim());

    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_temperatureBuffer, m_config->getNumCells(), 0.0f);
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_oldTemperatureBuffer, m_config->getNumCells(), 0.0f);
    m_allocatedTextureData += ShaderProgram::genTexture(m_temperatureTexture, m_config->getGridDim());

    m_allocatedSSBOData += ShaderProgram::genSSBO<vec4>(m_vorticityBuffer, m_config->getNumCells(), vec4(0.0f));
    m_allocatedSSBOData += ShaderProgram::genSSBO<vec4>(m_vorticityForceBuffer, m_config->getNumCells(), vec4(0.0f));

    m_stats->setStorage(m_allocatedTextureDataStatIndex, m_allocatedTextureData);
    m_stats->setStorage(m_allocatedDataStatIndex, m_allocatedSSBOData);
}

void EulerSolverGPU::initCGS(){
    m_cgs.init(m_config->getNumCells(), 0, m_minusDivBuffer, m_pressureBuffer);

    std::function<void(GLuint, GLuint, GLuint, int, bool)> sparseMatVec =
    [this](GLuint, GLuint dBuf, GLuint AdBuf, int, bool dispatch) {
        m_sparseMatVecShader.use();
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, dBuf);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_isAirBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, AdBuf);
        glUniform1i(ShaderProgram::getVarLoc("gridX"), m_config->getGridX());
        glUniform1i(ShaderProgram::getVarLoc("gridY"), m_config->getGridY());
        glUniform1i(ShaderProgram::getVarLoc("gridZ"), m_config->getGridZ());
        glUniform1f(ShaderProgram::getVarLoc("h"), m_config->getH());
        if (dispatch){
            m_sparseMatVecShader.dispatch((m_config->getGridDim() + 7) / 8);
            ShaderProgram::SSBOBarrier();
        }
    };
    m_cgs.setCustomMatVec(sparseMatVec);
    m_cgs.setAccuracyFirst(m_config->getAccuracyFirst());
    m_cgs.setPrecond([this](GLuint zBuffer, GLuint rBuffer, bool dispatch) {
        MGPrecond(zBuffer, rBuffer, dispatch);
    });

    uvec3 dim = m_config->getGridDim();
    vector<DispatchParams> params = {};
    vector<DispatchParams> linearParams = {};
    for (int i = 0; i < (int)m_zBuffers.size(); i++)
    {
        linearParams.push_back((DispatchParams){(dim.x * dim.y * dim.z + 255) / 256, 1, 1});
        params.push_back((DispatchParams){(dim.x + 7u) / 8u, (dim.y + 7u) / 8u, (dim.z + 7u) / 8u});
        dim = (dim + 1u) / 2u;
    }
    m_indirectParamsIndex = m_cgs.addDispatchParams(params);
    m_cgs.addDispatchParams(linearParams);
    m_indirectBuffer = m_cgs.getIndirectBuffer();

    m_allocatedSSBOData += m_cgs.getAllocatedSSBOData();
    m_stats->setStorage(m_allocatedDataStatIndex, m_allocatedSSBOData);
}

EulerSolverGPU::EulerSolverGPU(shared_ptr<EulerSolverGPUConfig> config) 
: ISolver(move(config), "FLIP GPU Solver"), m_config(static_pointer_cast<EulerSolverGPUConfig>(m_baseConfig)) {
    m_advectionStatIndex          = m_stats->registerTimer("Advection");
    m_sourceStatIndex             = m_stats->registerTimer("Source");
    m_integrationStatIndex        = m_stats->registerTimer("Integration");
    m_incompressibilityStatIndex  = m_stats->registerTimer("Incompressibility");

    m_numCellsStatIndex = m_stats->registerCounter("Num Cells");
    m_allocatedTextureDataStatIndex = m_stats->registerStorage("Allocated Texture Data");

    m_advectTimer.init();
    m_sourceTimer.init();
    m_integrateTimer.init();
    m_incompressibilityTimer.init();

    m_divergenceVal = m_config->getDivergenceFactor();
    m_isSingular = !(any(m_config->getOpenBoundsX()) || any(m_config->getOpenBoundsY()) || any(m_config->getOpenBoundsZ()));
    
    ShaderProgram::loadCompute(m_advectFieldShader, "src/shaders/euler/advectField.glsl");
    ShaderProgram::loadCompute(m_macCormackFieldShader, "src/shaders/euler/macCormackField.glsl");
    ShaderProgram::loadCompute(m_advectShader, "src/shaders/euler/advect.glsl");
    ShaderProgram::loadCompute(m_macCormackShader, "src/shaders/euler/macCormack.glsl");
    ShaderProgram::loadCompute(m_sourceShader, "src/shaders/euler/source.glsl");
    ShaderProgram::loadCompute(m_computeVorticityShader, "src/shaders/euler/computevorticity.glsl");
    ShaderProgram::loadCompute(m_computeVorticityForceShader, "src/shaders/euler/computevorticityforce.glsl");
    ShaderProgram::loadCompute(m_integrateShader, "src/shaders/euler/integrate.glsl");
    ShaderProgram::loadCompute(m_setDivergenceShader, "src/shaders/incompressibility/setdivergence.glsl");
    ShaderProgram::loadCompute(m_mgCoarseIsAir, "src/shaders/incompressibility/multigrid/coarseisair.glsl");
    ShaderProgram::loadCompute(m_setAirCellsToZeroShader, "src/shaders/incompressibility/setaircellstozero.glsl");
    ShaderProgram::loadCompute(m_mgSmooth, "src/shaders/incompressibility/multigrid/smooth.glsl");
    ShaderProgram::loadCompute(m_mgRestrict, "src/shaders/incompressibility/multigrid/restrict.glsl");
    ShaderProgram::loadCompute(m_mgProlongate, "src/shaders/incompressibility/multigrid/prolongate.glsl");
    ShaderProgram::loadCompute(m_sparseMatVecShader, "src/shaders/incompressibility/matvec.glsl");
    ShaderProgram::loadCompute(m_computeMinusDivShader, "src/shaders/incompressibility/computeminusdiv.glsl");
    ShaderProgram::loadCompute(m_pressureToVelShader, "src/shaders/incompressibility/pressuretovel.glsl");
    createBuffers();

    initCGS();

    source();
    precomputeCoarseIsAir();
}

EulerSolverGPU::~EulerSolverGPU() {
    deleteBuffers();
}

void EulerSolverGPU::reload() {
    m_config = static_pointer_cast<EulerSolverGPUConfig>(m_baseConfig);
    m_config->loadOpenGl();
    m_isSingular = !(any(m_config->getOpenBoundsX()) || any(m_config->getOpenBoundsY()) || any(m_config->getOpenBoundsZ()));

    m_divergenceVal = m_config->getDivergenceFactor();

    m_advectFieldShader.reload();
    m_macCormackFieldShader.reload();
    m_advectShader.reload();
    m_macCormackShader.reload();
    m_sourceShader.reload();
    m_computeVorticityShader.reload();
    m_computeVorticityForceShader.reload(); 
    m_integrateShader.reload();
    m_setDivergenceShader.reload();
    m_mgCoarseIsAir.reload();
    m_setAirCellsToZeroShader.reload();
    m_mgSmooth.reload();
    m_mgRestrict.reload();
    m_mgProlongate.reload();
    m_sparseMatVecShader.reload();
    m_computeMinusDivShader.reload();
    m_pressureToVelShader.reload();
    createBuffers();
    
    initCGS();

    ISolver::reload();
    
    source();
    precomputeCoarseIsAir();
}

ivec3 EulerSolverGPU::cellToCoord(int cell, int nx, int ny){
    int column = cell % nx;
    int rest = (cell - column) / nx;
    int row = rest % ny;
    int layer = (rest - row) / ny;
    return ivec3(column, row, layer);
}

vec3 EulerSolverGPU::cellToPos(int cell, int nx, int ny, int nz){
    ivec3 coord = cellToCoord(cell, nx, ny);
    vec3 pos = ((vec3)coord - vec3(nx - 1, ny - 1, nz - 1) * 0.5f) * m_config->getH();
    return pos;
}

void EulerSolverGPU::advectVelocity(GLuint oldBuffer, GLuint buffer, GLuint tempBuffer, GLuint posBuffer, int axis){
    vec3 minPos = cellToPos(0, m_config->getGridX(), m_config->getGridY(), m_config->getGridZ()) - vec3(m_config->getH() * 0.5);
    vec3 maxPos = cellToPos(m_config->getNumCells() - 1, m_config->getGridX(), m_config->getGridY(), m_config->getGridZ()) + vec3(m_config->getH() * 0.5);
    ivec3 addDim = ivec3(0);
    addDim[axis] = 1;

    ShaderProgram::SSBOBarrier();

    m_advectShader.use();
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_oldVelXBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_oldVelYBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, m_oldVelZBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, buffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, oldBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, posBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 6, m_isAirBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 7, m_uBuffer);

    glUniform3i(ShaderProgram::getVarLoc("gridDim"), m_config->getGridDim().x, m_config->getGridDim().y, m_config->getGridDim().z);
    glUniform3i(ShaderProgram::getVarLoc("addDim"), addDim.x, addDim.y, addDim.z);
    glUniform1f(ShaderProgram::getVarLoc("h"), m_config->getH());
    glUniform1f(ShaderProgram::getVarLoc("dt"), m_config->getDt());
    glUniform3f(ShaderProgram::getVarLoc("minPos"), minPos.x, minPos.y, minPos.z);
    glUniform3f(ShaderProgram::getVarLoc("maxPos"), maxPos.x, maxPos.y, maxPos.z);

    m_advectShader.dispatch((m_config->getGridDim() + 7) / 8);

    ShaderProgram::SSBOBarrier();

    m_advectShader.use();
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_oldVelXBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_oldVelYBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, m_oldVelZBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, tempBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, buffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, 0);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 6, m_isAirBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 7, m_uBuffer);

    glUniform3i(ShaderProgram::getVarLoc("gridDim"), m_config->getGridDim().x, m_config->getGridDim().y, m_config->getGridDim().z);
    glUniform3i(ShaderProgram::getVarLoc("addDim"), addDim.x, addDim.y, addDim.z);
    glUniform1f(ShaderProgram::getVarLoc("h"), -m_config->getH());
    glUniform1f(ShaderProgram::getVarLoc("dt"), m_config->getDt());
    glUniform3f(ShaderProgram::getVarLoc("minPos"), minPos.x, minPos.y, minPos.z);
    glUniform3f(ShaderProgram::getVarLoc("maxPos"), maxPos.x, maxPos.y, maxPos.z);

    m_advectShader.dispatch((m_config->getGridDim() + 7) / 8);

    ShaderProgram::SSBOBarrier();

    m_macCormackShader.use();
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, buffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, tempBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, oldBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, posBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, m_isAirBuffer);

    glUniform3i(ShaderProgram::getVarLoc("gridDim"), m_config->getGridDim().x, m_config->getGridDim().y, m_config->getGridDim().z);
    glUniform3i(ShaderProgram::getVarLoc("addDim"), addDim.x, addDim.y, addDim.z);
    glUniform1f(ShaderProgram::getVarLoc("h"), m_config->getH());
    glUniform1f(ShaderProgram::getVarLoc("dt"), m_config->getDt());
    glUniform3f(ShaderProgram::getVarLoc("minPos"), minPos.x, minPos.y, minPos.z);
    glUniform3f(ShaderProgram::getVarLoc("maxPos"), maxPos.x, maxPos.y, maxPos.z);

    m_macCormackShader.dispatch((m_config->getGridDim() + 7) / 8);
}

void EulerSolverGPU::advectField(GLuint& oldBuffer, GLuint& buffer, GLuint tempBuffer, GLuint posBuffer) {
    swap(buffer, oldBuffer);

    vec3 minPos = cellToPos(0, m_config->getGridX(), m_config->getGridY(), m_config->getGridZ()) - vec3(m_config->getH() * 0.5);
    vec3 maxPos = cellToPos(m_config->getNumCells() - 1, m_config->getGridX(), m_config->getGridY(), m_config->getGridZ()) + vec3(m_config->getH() * 0.5);
    
    ShaderProgram::SSBOBarrier();

    m_advectFieldShader.use();
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_oldVelXBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_oldVelYBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, m_oldVelZBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, buffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, oldBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, posBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 6, m_isAirBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 7, m_uBuffer);
    glUniform3i(ShaderProgram::getVarLoc("gridDim"), m_config->getGridDim().x, m_config->getGridDim().y, m_config->getGridDim().z);
    glUniform1f(ShaderProgram::getVarLoc("h"), m_config->getH());
    glUniform1f(ShaderProgram::getVarLoc("dt"), m_config->getDt());
    glUniform3f(ShaderProgram::getVarLoc("minPos"), minPos.x, minPos.y, minPos.z);
    glUniform3f(ShaderProgram::getVarLoc("maxPos"), maxPos.x, maxPos.y, maxPos.z);
    m_advectFieldShader.dispatch((m_config->getGridDim() + 7) / 8);

    ShaderProgram::SSBOBarrier();

    m_advectFieldShader.use();
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_oldVelXBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_oldVelYBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, m_oldVelZBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, tempBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, buffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, 0);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 6, m_isAirBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 7, m_uBuffer);
    glUniform3i(ShaderProgram::getVarLoc("gridDim"), m_config->getGridDim().x, m_config->getGridDim().y, m_config->getGridDim().z);
    glUniform1f(ShaderProgram::getVarLoc("h"), m_config->getH());
    glUniform1f(ShaderProgram::getVarLoc("dt"), -m_config->getDt());
    glUniform3f(ShaderProgram::getVarLoc("minPos"), minPos.x, minPos.y, minPos.z);
    glUniform3f(ShaderProgram::getVarLoc("maxPos"), maxPos.x, maxPos.y, maxPos.z);
    m_advectFieldShader.dispatch((m_config->getGridDim() + 7) / 8);

    ShaderProgram::SSBOBarrier();

    m_macCormackFieldShader.use();
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, buffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, tempBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, oldBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, posBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, m_isAirBuffer);
    glUniform3i(ShaderProgram::getVarLoc("gridDim"), m_config->getGridDim().x, m_config->getGridDim().y, m_config->getGridDim().z);
    glUniform1f(ShaderProgram::getVarLoc("h"), m_config->getH());
    glUniform1f(ShaderProgram::getVarLoc("dt"), m_config->getDt());
    glUniform3f(ShaderProgram::getVarLoc("minPos"), minPos.x, minPos.y, minPos.z);
    glUniform3f(ShaderProgram::getVarLoc("maxPos"), maxPos.x, maxPos.y, maxPos.z);
    m_macCormackFieldShader.dispatch((m_config->getGridDim() + 7) / 8);
}

void EulerSolverGPU::advect(){
    swap(m_velXBuffer, m_oldVelXBuffer);
    swap(m_velYBuffer, m_oldVelYBuffer);
    swap(m_velZBuffer, m_oldVelZBuffer);
    
    advectField(m_oldDensityBuffer, m_densityBuffer, m_tempVelBuffer, m_oldPosBuffer);
    advectField(m_oldTemperatureBuffer, m_temperatureBuffer, m_tempVelBuffer, m_oldPosBuffer);

    advectVelocity(m_oldVelXBuffer, m_velXBuffer, m_tempVelBuffer, m_oldPosBuffer, 0);
    advectVelocity(m_oldVelYBuffer, m_velYBuffer, m_tempVelBuffer, m_oldPosBuffer, 1);
    advectVelocity(m_oldVelZBuffer, m_velZBuffer, m_tempVelBuffer, m_oldPosBuffer, 2);
}

void EulerSolverGPU::source(){
    ShaderProgram::SSBOBarrier();

    m_sourceShader.use();
    
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_densityBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_temperatureBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, m_config->getInitializer()->getGridBuffer());
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, m_isAirBuffer);

    glUniform3i(ShaderProgram::getVarLoc("gridDim"), m_config->getGridDim().x, m_config->getGridDim().y, m_config->getGridDim().z);
    glUniform1f(ShaderProgram::getVarLoc("h"), m_config->getH());
    glUniform1f(ShaderProgram::getVarLoc("dt"), m_config->getDt());

    vec3 minSource = m_config->getInitializer()->min(1.0f);
    vec3 maxSource = m_config->getInitializer()->max(1.0f);
    ivec3 sourceGridDim = m_config->getInitializer()->getGridDim();
    glUniform3f(ShaderProgram::getVarLoc("minDensitySourcePos"), minSource.x, minSource.y, minSource.z);
    glUniform3f(ShaderProgram::getVarLoc("maxDensitySourcePos"), maxSource.x, maxSource.y, maxSource.z);
    glUniform3i(ShaderProgram::getVarLoc("sourceGridDim"), sourceGridDim.x, sourceGridDim.y, sourceGridDim.z);

    glUniform2i(ShaderProgram::getVarLoc("openBoundsX"), m_config->getOpenBoundsX().x ? 1 : 0, m_config->getOpenBoundsX().y ? 1 : 0);
    glUniform2i(ShaderProgram::getVarLoc("openBoundsY"), m_config->getOpenBoundsY().x ? 1 : 0, m_config->getOpenBoundsY().y ? 1 : 0);
    glUniform2i(ShaderProgram::getVarLoc("openBoundsZ"), m_config->getOpenBoundsZ().x ? 1 : 0, m_config->getOpenBoundsZ().y ? 1 : 0);

    glUniform1f(ShaderProgram::getVarLoc("densityDecreaseRate"), m_config->getDensityDecreaseRate());
    glUniform1f(ShaderProgram::getVarLoc("temperatureDecreaseRate"), m_config->getTemperatureDecreaseRate());

    m_sourceShader.dispatch((m_config->getGridDim() + 7) / 8);
}

void EulerSolverGPU::integrate(){
    if (m_config->getVorticityFactor() > 0){
        ShaderProgram::SSBOBarrier();
    
        m_computeVorticityShader.use();
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_velXBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_velYBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, m_velZBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, m_vorticityBuffer);
        glUniform1i(ShaderProgram::getVarLoc("gridX"), m_config->getGridX());
        glUniform1i(ShaderProgram::getVarLoc("gridY"), m_config->getGridY());
        glUniform1i(ShaderProgram::getVarLoc("gridZ"), m_config->getGridZ());
        glUniform1f(ShaderProgram::getVarLoc("h"), m_config->getH());
        m_computeVorticityShader.dispatch((m_config->getGridDim() + 7) / 8);
    
        ShaderProgram::SSBOBarrier();
    
        m_computeVorticityForceShader.use();
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_vorticityBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_vorticityForceBuffer);
        glUniform1i(ShaderProgram::getVarLoc("gridX"), m_config->getGridX());
        glUniform1i(ShaderProgram::getVarLoc("gridY"), m_config->getGridY());
        glUniform1i(ShaderProgram::getVarLoc("gridZ"), m_config->getGridZ());
        glUniform1f(ShaderProgram::getVarLoc("h"), m_config->getH());
        float eps = m_config->getVorticityFactor();
        eps = std::min(eps, 0.1f / m_config->getDt()) * std::min(1.0f, 2.0f / m_config->getH());
        glUniform1f(ShaderProgram::getVarLoc("eps"), eps);
        m_computeVorticityForceShader.dispatch((m_config->getGridDim() + 7) / 8);
    }

    ShaderProgram::SSBOBarrier();

    m_integrateShader.use();
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_velXBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_velYBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, m_velZBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, m_densityBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, m_temperatureBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, m_vorticityForceBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 6, m_isAirBuffer);
    glUniform3i(ShaderProgram::getVarLoc("gridDim"), m_config->getGridDim().x, m_config->getGridDim().y, m_config->getGridDim().z);
    glUniform1f(ShaderProgram::getVarLoc("h"), m_config->getH());
    glUniform1f(ShaderProgram::getVarLoc("dt"), m_config->getDt());
    glUniform1f(ShaderProgram::getVarLoc("flotAlpha"), m_config->getFlotAlpha());
    glUniform1f(ShaderProgram::getVarLoc("flotBeta"), m_config->getFlotBeta());
    m_integrateShader.dispatch((m_config->getGridDim() + 7) / 8);

    ShaderProgram::SSBOBarrier();

    m_setDivergenceShader.use();
    shared_ptr<FluidInitializer> densitySource = m_config->getInitializer();
    vec3 minBounds = densitySource->min(1.0f);
    vec3 maxBounds = densitySource->max(1.0f);
    ivec3 sourceGridDim = densitySource->getGridDim();
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, getDivergenceBuffer());
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, densitySource->getGridBuffer());

    glUniform3f(ShaderProgram::getVarLoc("minSourceBounds"), minBounds.x, minBounds.y, minBounds.z);
    glUniform3f(ShaderProgram::getVarLoc("maxSourceBounds"), maxBounds.x, maxBounds.y, maxBounds.z);
    glUniform3i(ShaderProgram::getVarLoc("sourceGridDim"), sourceGridDim.x, sourceGridDim.y, sourceGridDim.z);
    glUniform3i(ShaderProgram::getVarLoc("gridDim"), m_config->getGridDim().x, m_config->getGridDim().y, m_config->getGridDim().z);
    glUniform1f(ShaderProgram::getVarLoc("h"), m_config->getH());
    glUniform1f(ShaderProgram::getVarLoc("divergenceMag"), m_divergenceVal);
    m_divergenceVal *= exp(-m_config->getDt() / m_config->getDivergenceTau());
    if (m_divergenceVal * m_config->getH() < 1e-4f) m_divergenceVal = 0.0f;

    m_setDivergenceShader.dispatch((m_config->getGridDim() + 7) / 8);
}

void EulerSolverGPU::precomputeCoarseIsAir(bool dispatch){

    ShaderProgram::SSBOBarrier();

    ivec3 dim = m_config->getGridDim();

    m_mgCoarseIsAir.use();
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_isAirBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_coarseIsAirBuffers[0]);
    glUniform1i(ShaderProgram::getVarLoc("gridX"), dim.x);
    glUniform1i(ShaderProgram::getVarLoc("gridY"), dim.y);
    glUniform1i(ShaderProgram::getVarLoc("gridZ"), dim.z);
    glUniform1i(ShaderProgram::getVarLoc("coarseGridX"), dim.x);
    glUniform1i(ShaderProgram::getVarLoc("coarseGridY"), dim.y);
    glUniform1i(ShaderProgram::getVarLoc("coarseGridZ"), dim.z);

    if (dispatch){
        m_mgCoarseIsAir.dispatch((dim + 7) / 8);
        ShaderProgram::SSBOBarrier();
    } else {
        ShaderProgram::indirectDispatch(m_indirectBuffer, (m_indirectParamsIndex + 0) * sizeof(DispatchParams));
        ShaderProgram::indirectBarrier();
    }

    for (int l = 0; l < (int)m_zBuffers.size() - 1; l++)
    {
        ivec3 coarseDim = (dim + 1) / 2;
        m_mgCoarseIsAir.use();
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_coarseIsAirBuffers[l]);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_coarseIsAirBuffers[l+1]);
        glUniform1i(ShaderProgram::getVarLoc("gridX"), dim.x);
        glUniform1i(ShaderProgram::getVarLoc("gridY"), dim.y);
        glUniform1i(ShaderProgram::getVarLoc("gridZ"), dim.z);
        glUniform1i(ShaderProgram::getVarLoc("coarseGridX"), coarseDim.x);
        glUniform1i(ShaderProgram::getVarLoc("coarseGridY"), coarseDim.y);
        glUniform1i(ShaderProgram::getVarLoc("coarseGridZ"), coarseDim.z);

        if (dispatch) {
            m_mgCoarseIsAir.dispatch((coarseDim + 7) / 8);
            ShaderProgram::SSBOBarrier();
        } else {
            ShaderProgram::indirectDispatch(m_indirectBuffer, (m_indirectParamsIndex + l+1) * sizeof(DispatchParams));
            ShaderProgram::indirectBarrier();
        }

        dim = coarseDim;
    }
}

void EulerSolverGPU::smooth(int l, int color, ivec3 dim, bool dispatch){
    m_mgSmooth.use();
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_rBuffers[l]);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_coarseIsAirBuffers[l]);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, m_zBuffers[l]);
    glUniform1i(ShaderProgram::getVarLoc("color"), color);
    glUniform1i(ShaderProgram::getVarLoc("gridX"), dim.x);
    glUniform1i(ShaderProgram::getVarLoc("gridY"), dim.y);
    glUniform1i(ShaderProgram::getVarLoc("gridZ"), dim.z);
    glUniform1i(ShaderProgram::getVarLoc("isAllFluid"), 0);

    if (dispatch){
        m_mgSmooth.dispatch((dim + 7) / 8);
        ShaderProgram::SSBOBarrier();
    } else {
        ShaderProgram::indirectDispatch(m_indirectBuffer, (m_indirectParamsIndex + l) * sizeof(DispatchParams));
        ShaderProgram::indirectBarrier();
    }
}

void EulerSolverGPU::restrict(int l, ivec3 dim, bool dispatch) {
    ivec3 coarseDim = (dim + 1) / 2;
    m_mgRestrict.use();
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_rBuffers[l]);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_rBuffers[l+1]);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, m_coarseIsAirBuffers[l]);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, m_zBuffers[l]);
    glUniform1i(ShaderProgram::getVarLoc("gridX"), dim.x);
    glUniform1i(ShaderProgram::getVarLoc("gridY"), dim.y);
    glUniform1i(ShaderProgram::getVarLoc("gridZ"), dim.z);
    glUniform1i(ShaderProgram::getVarLoc("coarseGridX"), coarseDim.x);
    glUniform1i(ShaderProgram::getVarLoc("coarseGridY"), coarseDim.y);
    glUniform1i(ShaderProgram::getVarLoc("coarseGridZ"), coarseDim.z);
    glUniform1i(ShaderProgram::getVarLoc("isAllFluid"), 0);

    if (dispatch) {
        m_mgRestrict.dispatch((coarseDim + 7) / 8);
        ShaderProgram::SSBOBarrier();
    } else {
        ShaderProgram::indirectDispatch(m_indirectBuffer, (m_indirectParamsIndex + l+1) * sizeof(DispatchParams));
        ShaderProgram::indirectBarrier();
    }
}

void EulerSolverGPU::prolongate(int l, ivec3 dim, bool dispatch){
    m_mgProlongate.use();
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_zBuffers[l]);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_zBuffers[l+1]);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, m_coarseIsAirBuffers[l]);
    glUniform1i(ShaderProgram::getVarLoc("gridX"), dim.x);
    glUniform1i(ShaderProgram::getVarLoc("gridY"), dim.y);
    glUniform1i(ShaderProgram::getVarLoc("gridZ"), dim.z);
    glUniform1i(ShaderProgram::getVarLoc("coarseGridX"), (dim.x + 1) / 2);
    glUniform1i(ShaderProgram::getVarLoc("coarseGridY"), (dim.y + 1) / 2);
    glUniform1i(ShaderProgram::getVarLoc("coarseGridZ"), (dim.z + 1) / 2);
    glUniform1i(ShaderProgram::getVarLoc("isAllFluid"), 0);

    if (dispatch) {
        m_mgProlongate.dispatch((dim + 7) / 8);
        ShaderProgram::SSBOBarrier();
    } else {
        ShaderProgram::indirectDispatch(m_indirectBuffer, (m_indirectParamsIndex + l) * sizeof(DispatchParams));
        ShaderProgram::indirectBarrier();
    }
}

void EulerSolverGPU::MGPrecond(GLuint zBuffer, GLuint rBuffer, bool dispatch) {
    const int RED = 0;
    const int BLACK = 1;

    ivec3 dim = m_config->getGridDim();
    vector<ivec3> dims = {};

    MatOps* matOps = m_cgs.getMatOps();
    matOps->copy(rBuffer, m_rBuffers[0], dim.x * dim.y * dim.z, dispatch);
    if (!dispatch) {
        ShaderProgram::indirectDispatch(m_indirectBuffer, (m_indirectParamsIndex + (int)m_zBuffers.size() + 0) * sizeof(DispatchParams));
        ShaderProgram::indirectBarrier();
    }

    for (int l = 0; l < (int)m_zBuffers.size() - 1; l++)
    {
        dims.push_back(dim);
        int n = dim.x * dim.y * dim.z;

        matOps->clear(m_zBuffers[l], n, 0.0f, dispatch);
        if (!dispatch) {
            ShaderProgram::indirectDispatch(m_indirectBuffer, (m_indirectParamsIndex + (int)m_zBuffers.size() + l) * sizeof(DispatchParams));
            ShaderProgram::indirectBarrier();
        }

        // Pre-smooth
        for (int nu = 0; nu < 2; nu++){
            smooth(l, RED, dim, dispatch);
            smooth(l, BLACK, dim, dispatch);
        }
        // Restrict
        restrict(l, dim, dispatch);

        dim = (dim + 1) / 2;
    }

    int last = (int)m_zBuffers.size() - 1;
    matOps->clear(m_zBuffers[last], dim.x * dim.y * dim.z, 0.0f, dispatch);
    if (!dispatch) {
        ShaderProgram::indirectDispatch(m_indirectBuffer, (m_indirectParamsIndex + (int)m_zBuffers.size() + last) * sizeof(DispatchParams));
        ShaderProgram::indirectBarrier();
    }
    for (int i = 0; i < 2; i++)
    {
        smooth(last, RED, dim, dispatch);
        smooth(last, BLACK, dim, dispatch);
        smooth(last, BLACK, dim, dispatch);
        smooth(last, RED, dim, dispatch);
    }

    for (int l = (int)m_zBuffers.size() - 2; l >= 0; l--)
    {
        dim = dims[l];
        
        // Prolongate
        prolongate(l, dim, dispatch);

        // Post-smooth
        for (int nu = 0; nu < 2; nu++)
        {
            smooth(l, BLACK, dim, dispatch);
            smooth(l, RED, dim, dispatch);
        }
    }

    matOps->copy(m_zBuffers[0], zBuffer, dim.x * dim.y * dim.z, dispatch);
    if (!dispatch) {
        ShaderProgram::indirectDispatch(m_indirectBuffer, (m_indirectParamsIndex + (int)m_zBuffers.size() + 0) * sizeof(DispatchParams));
        ShaderProgram::indirectBarrier();
    }
}

void EulerSolverGPU::solveIncompressibility(int iterations, float tol, bool useCGS){
    ShaderProgram::SSBOBarrier();

    if (useCGS){
        m_computeMinusDivShader.use();
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_velXBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_velYBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, m_velZBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, m_zeroBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, m_isAirBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, m_minusDivBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 6, m_divergenceBuffer);
        glUniform1i(ShaderProgram::getVarLoc("gridX"), m_config->getGridX());
        glUniform1i(ShaderProgram::getVarLoc("gridY"), m_config->getGridY());
        glUniform1i(ShaderProgram::getVarLoc("gridZ"), m_config->getGridZ());
        glUniform1f(ShaderProgram::getVarLoc("h"), m_config->getH());
        glUniform1f(ShaderProgram::getVarLoc("density"), 0.0f);
        glUniform1f(ShaderProgram::getVarLoc("densityMultiplier"), 1);
        m_computeMinusDivShader.dispatch((m_config->getGridDim() + 7) / 8);

        ShaderProgram::SSBOBarrier();

        m_setAirCellsToZeroShader.use();
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_isAirBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_pressureBuffer);
        glUniform1i(ShaderProgram::getVarLoc("gridX"), m_config->getGridX());
        glUniform1i(ShaderProgram::getVarLoc("gridY"), m_config->getGridY());
        glUniform1i(ShaderProgram::getVarLoc("gridZ"), m_config->getGridZ());
        glUniform1f(ShaderProgram::getVarLoc("h"), m_config->getH());
        m_setAirCellsToZeroShader.dispatch((m_config->getGridDim() + 7) / 8);

        DispatchParams sparseMatVecParams = { 
            (uint)(m_config->getGridX() + 7) / 8, 
            (uint)(m_config->getGridY() + 7) / 8, 
            (uint)(m_config->getGridZ() + 7) / 8 
        };
        m_cgs.solve(iterations, tol, sparseMatVecParams, true, m_isSingular);
    
        ShaderProgram::SSBOBarrier();
    
        m_pressureToVelShader.use();
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_pressureBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_isAirBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, m_velXBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, m_velYBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, m_velZBuffer);
        glUniform1i(ShaderProgram::getVarLoc("gridX"), m_config->getGridX());
        glUniform1i(ShaderProgram::getVarLoc("gridY"), m_config->getGridY());
        glUniform1i(ShaderProgram::getVarLoc("gridZ"), m_config->getGridZ());
        glUniform1f(ShaderProgram::getVarLoc("h"), m_config->getH());
        m_pressureToVelShader.dispatch((m_config->getGridDim() + 7) / 8);
    }
}

void EulerSolverGPU::update(){
    if (m_isPaused) return;

    auto lockedObstacle = m_obstacle.lock();

    m_advectTimer.beginFrame();
    advect();
    m_advectTimer.endFrame();

    m_sourceTimer.beginFrame();
    source();
    m_sourceTimer.endFrame();

    m_integrateTimer.beginFrame();
    integrate();
    m_integrateTimer.endFrame();

    m_incompressibilityTimer.beginFrame();
    solveIncompressibility(m_config->getCgMaxIter(), m_config->getCgTol(), true);
    m_incompressibilityTimer.endFrame();

    attributeToTexture(m_densityBuffer, m_densityTexture);
    
    m_stats->setTimer(m_advectionStatIndex,         m_advectTimer.getLastResultMs());
    m_stats->setTimer(m_sourceStatIndex,            m_sourceTimer.getLastResultMs());
    m_stats->setTimer(m_integrationStatIndex,       m_integrateTimer.getLastResultMs());
    m_stats->setTimer(m_incompressibilityStatIndex, m_incompressibilityTimer.getLastResultMs());
}

void EulerSolverGPU::attributeToTexture(GLuint attributesBuffer, GLuint tex){
    glMemoryBarrier(GL_PIXEL_BUFFER_BARRIER_BIT);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, attributesBuffer);
    glBindTexture(GL_TEXTURE_3D, tex);
    glTexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, 0, m_config->getGridX(), m_config->getGridY(), m_config->getGridZ(),
                    GL_RED, GL_FLOAT, (void*)0);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
}