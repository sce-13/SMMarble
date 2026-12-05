#include "smm_common.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int grade;
} smmObj_nodeGrade_t;

void* smmObj_genNodeGradeObj(const char* name, int type, int credit, int energy, int grade)
{
    if (name == NULL || strlen(name) >= MAX_CHARNAME ||
        grade < 0 || grade >= SMM_GRADE_COUNT)
        return NULL;

    smmObj_nodeGrade_t* obj = malloc(sizeof *obj);
    if (obj != NULL) {
        strcpy(obj->name, name);
        obj->type = type;
        obj->credit = credit;
        obj->energy = energy;
        obj->grade = grade;
    }
    return obj;
}

const char* smmObj_getNodeGradeName(const void* obj)
{
    return ((const smmObj_nodeGrade_t*)obj)->name;
}

int smmObj_getNodeGradeType(const void* obj)
{
    return ((const smmObj_nodeGrade_t*)obj)->type;
}

int smmObj_getNodeGradeCredit(const void* obj)
{
    return ((const smmObj_nodeGrade_t*)obj)->credit;
}

int smmObj_getNodeGradeEnergy(const void* obj)
{
    return ((const smmObj_nodeGrade_t*)obj)->energy;
}

const char* smmObj_getGradeName(const void* obj)
{
    static const char* const grades[SMM_GRADE_COUNT] = {
        "A+", "A0", "A-", "B+", "B0", "B-", "C+", "C0", "C-"
    };
    return grades[((const smmObj_nodeGrade_t*)obj)->grade];
}
