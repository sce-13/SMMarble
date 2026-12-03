#ifndef smm_object_h
#define smm_object_h

typedef enum {
    SMMNODE_TYPE_LECTURE,
    SMMNODE_TYPE_RESTAURANT,
    SMMNODE_TYPE_LABORATORY,
    SMMNODE_TYPE_HOME,
    SMMNODE_TYPE_GOTOLAB,
    SMMNODE_TYPE_FOODCHANCE,
    SMMNODE_TYPE_FESTIVAL
} smmNode_e;

void* smmObj_genNodeGradeObj(const char* name, int type, int credit, int energy, int grade);
const char* smmObj_getNodeGradeName(const void* obj);
int smmObj_getNodeGradeType(const void* obj);
int smmObj_getNodeGradeCredit(const void* obj);
int smmObj_getNodeGradeEnergy(const void* obj);
const char* smmObj_getGradeName(const void* obj);

#endif
