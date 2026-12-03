//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    7


static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotolab",
    "foodChance",
    "festival"
};

static char smmGradeName[SMMNODE_MAX_GRADE][MAX_CHARNAME] = {
    "A+",
    "A0",
    "A-",
    "B+",
    "B0",
    "B-",
    "C+",
    "C0",
    "C-"
};

//grade point (4.3 scale)
static float smmGradePoint[SMMNODE_MAX_GRADE] = {
    4.3f, 4.0f, 3.7f,
    3.3f, 3.0f, 2.7f,
    2.3f, 2.0f, 1.7f
};


//one structure for board node, food card, festival card and grade record
typedef struct {
    char name[MAX_CHARNAME];    //node name / food name / festival mission / lecture name
    int type;
    int credit;
    int energy;
    int grade;
} smmObj_nodeGrade_t;


//object generation
void* smmObj_genNodeGradeObj(char* name, int type, int credit, int energy, int grade)
{
    smmObj_nodeGrade_t* ptr = (smmObj_nodeGrade_t*)malloc(sizeof(smmObj_nodeGrade_t));
    if (ptr == NULL)
        return NULL;

    strncpy(ptr->name, name, MAX_CHARNAME - 1);
    ptr->name[MAX_CHARNAME - 1] = '\0';
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return ptr;
}

void* smmObj_genFoodObj(char* name, int energy)
{
    return smmObj_genNodeGradeObj(name, SMMNODE_TYPE_FOODCHANCE, 0, energy, 0);
}

void* smmObj_genFestivalObj(char* mission)
{
    return smmObj_genNodeGradeObj(mission, SMMNODE_TYPE_FESTIVAL, 0, 0, 0);
}


//member retrieving
char* smmObj_getNodeGradeName(void* ptr)
{
    smmObj_nodeGrade_t* oPtr = (smmObj_nodeGrade_t*)ptr;
    return oPtr->name;
}

int smmObj_getNodeGradeType(void* ptr)
{
    smmObj_nodeGrade_t* oPtr = (smmObj_nodeGrade_t*)ptr;
    return oPtr->type;
}

int smmObj_getNodeGradeCredit(void* ptr)
{
    smmObj_nodeGrade_t* oPtr = (smmObj_nodeGrade_t*)ptr;
    return oPtr->credit;
}

int smmObj_getNodeGradeEnergy(void* ptr)
{
    smmObj_nodeGrade_t* oPtr = (smmObj_nodeGrade_t*)ptr;
    return oPtr->energy;
}

int smmObj_getNodeGradeGrade(void* ptr)
{
    smmObj_nodeGrade_t* oPtr = (smmObj_nodeGrade_t*)ptr;
    return oPtr->grade;
}


//element to string / value
char* smmObj_getTypeName(int type)
{
    if (type < 0 || type >= MAX_NODETYPE)
        return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(int grade)
{
    if (grade < 0 || grade >= SMMNODE_MAX_GRADE)
        return "unknown";
    return smmGradeName[grade];
}

float smmObj_getGradePoint(int grade)
{
    if (grade < 0 || grade >= SMMNODE_MAX_GRADE)
        return 0.0f;
    return smmGradePoint[grade];
}
