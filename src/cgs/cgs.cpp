#include "cgs.hpp"

using namespace std;

CGS::CGS() {
    m_matVec =
    [this](GLuint Abuf, GLuint dBuf, GLuint AdBuf, int n, bool dispatch) {
        m_matOps->matVec(Abuf, dBuf, AdBuf, n, dispatch);
    };
}
CGS::~CGS() {
    deleteBuffers();
}

void CGS::deleteBuffers(){
    ShaderProgram::deleteBuffer(m_ATABuffer);
    ShaderProgram::deleteBuffer(m_ATBuffer);
    ShaderProgram::deleteBuffer(m_ATbBuffer);
    ShaderProgram::deleteBuffer(m_zeroBuffer);
    ShaderProgram::deleteBuffer(m_dBuffer);
    ShaderProgram::deleteBuffer(m_AdBuffer);
    ShaderProgram::deleteBuffer(m_rBuffer);
    ShaderProgram::deleteBuffer(m_scalarBuffer);
    ShaderProgram::deleteBuffer(m_indirectBuffer);
    ShaderProgram::deleteBuffer(m_zBuffer);
    ShaderProgram::deleteBuffer(m_onesBuffer);
}

void CGS::initBuffers(){
    // glGenBuffers(1, &m_ATABuffer);
    // glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_ATABuffer);
    // glBufferData(GL_SHADER_STORAGE_BUFFER, m_n * m_n * sizeof(float), nullptr, GL_DYNAMIC_COPY);
    
    // glGenBuffers(1, &m_ATBuffer);
    // glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_ATBuffer);
    // glBufferData(GL_SHADER_STORAGE_BUFFER, m_n * m_n * sizeof(float), nullptr, GL_DYNAMIC_COPY);

    m_allocatedSSBOData = 0;

    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_ATbBuffer, m_n, 0.0f, GL_DYNAMIC_COPY);
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_zeroBuffer, m_n, 0.0f, GL_DYNAMIC_COPY);
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_onesBuffer, m_n, 1.0f, GL_DYNAMIC_COPY);
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_dBuffer, m_n, 0.0f, GL_DYNAMIC_COPY);
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_AdBuffer, m_n, 0.0f, GL_DYNAMIC_COPY);
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_zBuffer, m_n, 0.0f, GL_DYNAMIC_COPY);
    m_allocatedSSBOData += ShaderProgram::genSSBO<float>(m_rBuffer, m_n, 0.0f, GL_DYNAMIC_COPY);
    
    vector<float> scalars = vector<float>(NUM_SCALARS, 0);
    scalars[N_SCALAR_INDEX] = m_n;
    scalars[MINUS_ONE_SCALAR_INDEX] = -1;
    m_allocatedSSBOData += ShaderProgram::genDataSSBO<float>(m_scalarBuffer, NUM_SCALARS, scalars.data(), GL_DYNAMIC_COPY);

    m_dispatchParams = vector<DispatchParams>{
        {GLuint((m_n + 63) / 64), 1, 1},     // matVec
        {GLuint((m_n + 127) / 128), 1, 1},   // dot1
        {GLuint((m_n + 255) / 256), 1, 1},   // saxpy
        {1, 1, 1},                         // constant
    };

    glGenBuffers(1, &m_indirectBuffer);
    glBindBuffer(GL_DISPATCH_INDIRECT_BUFFER, m_indirectBuffer);
    glBufferData(GL_DISPATCH_INDIRECT_BUFFER, m_dispatchParams.size() * sizeof(DispatchParams), 
                                              m_dispatchParams.data(), GL_DYNAMIC_DRAW);
}

void CGS::compute_ATA_ATb(GLuint AMatrixbuffer, GLuint bMatrixBuffer){
    // m_matOps->transpose(AMatrixbuffer, m_ATBuffer, m_n);
    // m_matOps->multiply(m_ATBuffer, AMatrixbuffer, m_ATABuffer, m_n);
    // m_matOps->copy(m_ATABuffer, AMatrixbuffer, m_n * m_n);

    // m_matOps->matVec(m_ATBuffer, bMatrixBuffer, m_ATbBuffer, m_n);
    // m_matOps->copy(m_ATbBuffer, bMatrixBuffer, m_n);
}

void CGS::init(int n, GLuint ABuffer, GLuint bBuffer, GLuint xBuffer){
    this->m_n = n;
    deleteBuffers();
    initBuffers();
    
    m_stopProg.destroy();
    m_stopProg.create();
    m_stopProg.load(GL_COMPUTE_SHADER, "src/shaders/mat/cgs_stop_cond.glsl");
    m_stopProg.link();
    
    m_matOps = make_unique<MatOps>();
    
    this->m_ABuffer = ABuffer;
    this->m_bBuffer = bBuffer;
    this->m_xBuffer = xBuffer;
}

int CGS::addDispatchParams(vector<DispatchParams> params){
    int result = (int)m_dispatchParams.size();
    m_dispatchParams.insert(m_dispatchParams.end(), params.begin(), params.end());
    glBindBuffer(GL_DISPATCH_INDIRECT_BUFFER, m_indirectBuffer);
    glBufferData(GL_DISPATCH_INDIRECT_BUFFER, m_dispatchParams.size() * sizeof(DispatchParams), 
                                              m_dispatchParams.data(), GL_DYNAMIC_DRAW);
    return result;
}

void CGS::reloadArgs(GLuint ABuffer, GLuint bBuffer, GLuint xBuffer){
    this->m_ABuffer = ABuffer;
    this->m_bBuffer = bBuffer;
    this->m_xBuffer = xBuffer;
}

void CGS::swap_rtr_indices(){
    int temp = RTR_NEW_SCALAR_INDEX;
    RTR_NEW_SCALAR_INDEX = RTR_SCALAR_INDEX;
    RTR_SCALAR_INDEX = temp;
}

void CGS::project(GLuint buffer){
    static vector<int> projectionOperations = vector<int>(16,0);
    projectionOperations[MINUS_ONE_SCALAR_INDEX] = 1;
    projectionOperations[SUM_B_SCALAR_INDEX] = 1;
    projectionOperations[N_SCALAR_INDEX] = -1;

    // b = b - sum b : sum b = <b, (1)>, then b = b - sum_b / n * (1)
    m_matOps->dot(m_onesBuffer, buffer, m_scalarBuffer, m_n, SUM_B_SCALAR_INDEX);
    m_matOps->saxpy(buffer, m_onesBuffer, buffer, m_scalarBuffer, m_n, projectionOperations, true);
}

GLuint CGS::solve(int maxIter, float tol, DispatchParams matVecParams, bool reuse, bool projectB){
    m_dispatchParams[0] = matVecParams;
    glBindBuffer(GL_DISPATCH_INDIRECT_BUFFER, m_indirectBuffer);
    glBufferData(GL_DISPATCH_INDIRECT_BUFFER, m_dispatchParams.size() * sizeof(DispatchParams), 
                                              m_dispatchParams.data(), GL_DYNAMIC_DRAW);
    
    vector<int> xAlphaScalarOperations = vector<int>(16,0);
    vector<int> rAlphaScalarOperations = vector<int>(16,0);
    vector<int> betaScalarOperations = vector<int>(16,0);
    vector<int> minusOperations = vector<int>(16,0);

    RTR_SCALAR_INDEX = 0;
    RTR_NEW_SCALAR_INDEX = 1;

    // saxpy exponent operators
    minusOperations[MINUS_ONE_SCALAR_INDEX] = 1;
    
    xAlphaScalarOperations[RTR_NEW_SCALAR_INDEX] = 1;
    xAlphaScalarOperations[DTAD_SCALAR_INDEX] = -1;
    
    rAlphaScalarOperations[RTR_NEW_SCALAR_INDEX] = 1;
    rAlphaScalarOperations[DTAD_SCALAR_INDEX] = -1;
    rAlphaScalarOperations[MINUS_ONE_SCALAR_INDEX] = 1;
    
    betaScalarOperations[RTR_NEW_SCALAR_INDEX] = 1;
    betaScalarOperations[RTR_SCALAR_INDEX] = -1;
    
    vector<float> initScalars = vector<float>(NUM_SCALARS, 0.0f);
    initScalars[MINUS_ONE_SCALAR_INDEX] = -1.0f;
    initScalars[N_SCALAR_INDEX] = m_n;
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_scalarBuffer);
    glBufferData(GL_SHADER_STORAGE_BUFFER, initScalars.size() * sizeof(float), initScalars.data(), GL_DYNAMIC_DRAW);
    
    ShaderProgram::SSBOBarrier();

    // project b
    if (projectB) project(m_bBuffer);
    
    // clear x
    if (!reuse) m_matOps->copy(m_zeroBuffer, m_xBuffer, m_n, true);
    
    // Ad = A * x
    // r = b - Ad
    m_matVec(m_ABuffer, m_xBuffer, m_AdBuffer, m_n, true);
    m_matOps->saxpy(m_bBuffer, m_AdBuffer, m_rBuffer, m_scalarBuffer, m_n, minusOperations, true);

    if (projectB) project(m_rBuffer);
    
    // z = V(r)
    if (m_precond) m_precond(m_zBuffer, m_rBuffer, true);
    const GLuint R_BUFFER = m_precond ? m_zBuffer : m_rBuffer;
    
    // d = z
    m_matOps->copy(R_BUFFER, m_dBuffer, m_n, true);

    // compute rTrnew
    m_matOps->dot(m_rBuffer, R_BUFFER, m_scalarBuffer, m_n, glm::ivec3(RTR_NEW_SCALAR_INDEX, RTR0_SCALAR_INDEX, RTR_SCALAR_INDEX));
    m_matOps->dot(m_bBuffer, m_bBuffer, m_scalarBuffer, m_n, BTB_SCALAR_INDEX);
    for (int i = 0; i < maxIter; i++)
    {
        // Compute Ad
        ShaderProgram::indirectBarrier();
        m_matVec(m_ABuffer, m_dBuffer, m_AdBuffer, m_n, false);
        ShaderProgram::indirectDispatch(m_indirectBuffer, 0 * sizeof(DispatchParams));

        // Compute dTAd
        ShaderProgram::indirectBarrier();
        m_matOps->dotIndirect(
            m_dBuffer, 
            m_AdBuffer, 
            m_scalarBuffer, 
            m_indirectBuffer, 
            1 * sizeof(DispatchParams),
            3 * sizeof(DispatchParams),
            m_n, 
            DTAD_SCALAR_INDEX
        );
        //ShaderProgram::indirectDispatch(indirectBuffer, 1 * sizeof(DispatchParams));

        // alpha = rTrnew / dTad
        // Compute x += alpha * d
        ShaderProgram::indirectBarrier();
        m_matOps->saxpy(m_xBuffer, m_dBuffer, m_xBuffer, m_scalarBuffer, m_n, xAlphaScalarOperations, false);
        ShaderProgram::indirectDispatch(m_indirectBuffer, 2 * sizeof(DispatchParams));

        // Compute r -= alpha * Ad
        m_matOps->saxpy(m_rBuffer, m_AdBuffer, m_rBuffer, m_scalarBuffer, m_n, rAlphaScalarOperations, false);
        ShaderProgram::indirectDispatch(m_indirectBuffer, 2 * sizeof(DispatchParams));

        // z = V(r)
        ShaderProgram::indirectBarrier();
        if (m_precond) m_precond(m_zBuffer, m_rBuffer, false);

        // rTr<->rTrnew, Compute rTrnew 
        swap_rtr_indices();
        ShaderProgram::indirectBarrier();
        m_matOps->dotIndirect(
            m_rBuffer, 
            R_BUFFER, 
            m_scalarBuffer, 
            m_indirectBuffer,
            1 * sizeof(DispatchParams),
            3 * sizeof(DispatchParams),
            m_n, 
            RTR_NEW_SCALAR_INDEX
        );
        
        xAlphaScalarOperations = vector<int>(16,0);
        xAlphaScalarOperations[RTR_NEW_SCALAR_INDEX] = 1;
        xAlphaScalarOperations[DTAD_SCALAR_INDEX] = -1;
        rAlphaScalarOperations = vector<int>(16,0);
        rAlphaScalarOperations[RTR_NEW_SCALAR_INDEX] = 1;
        rAlphaScalarOperations[DTAD_SCALAR_INDEX] = -1;
        rAlphaScalarOperations[MINUS_ONE_SCALAR_INDEX] = 1;
        betaScalarOperations = vector<int>(16,0);
        betaScalarOperations[RTR_NEW_SCALAR_INDEX] = 1;
        betaScalarOperations[RTR_SCALAR_INDEX] = -1;
        
        // Compute d = r + rTrnew / rTr * d
        ShaderProgram::indirectBarrier();
        m_matOps->saxpy(R_BUFFER, m_dBuffer, m_dBuffer, m_scalarBuffer, m_n, betaScalarOperations, false);
        ShaderProgram::indirectDispatch(m_indirectBuffer, 2 * sizeof(DispatchParams));
        

        ShaderProgram::indirectBarrier();
        // Stop condition + clean scalar
        m_stopProg.use();
        glUniform1i(ShaderProgram::getVarLoc("rTrIndex"), RTR_NEW_SCALAR_INDEX);
        glUniform1i(ShaderProgram::getVarLoc("bTbIndex"), BTB_SCALAR_INDEX);
        glUniform1i(ShaderProgram::getVarLoc("rTr0ValueIndex"), RTR0_SCALAR_INDEX);
        glUniform1i(ShaderProgram::getVarLoc("numScalars"), NUM_SCALARS);
        glUniform1i(ShaderProgram::getVarLoc("numIndirectParams"), (int)m_dispatchParams.size());
        glUniform1f(ShaderProgram::getVarLoc("tol"), tol);
        glUniform1ui(ShaderProgram::getVarLoc("accuracyFirst"), m_accuracyFirst ? 1u : 0u);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_scalarBuffer);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_indirectBuffer);
        ShaderProgram::indirectDispatch(m_indirectBuffer, 3 * sizeof(DispatchParams));

        if (i % 5 == 4){
            ShaderProgram::indirectBarrier();
            float rTr = 0;
            float bTb = 0;
            glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_scalarBuffer);
            glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, RTR_NEW_SCALAR_INDEX * sizeof(float), sizeof(float), &rTr);
            glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, BTB_SCALAR_INDEX * sizeof(float), sizeof(float), &bTb);
            float target = m_accuracyFirst ? tol : max(tol, tol * tol * bTb);
            if (rTr < target) return m_xBuffer;
        }
    }
    return m_xBuffer;
}