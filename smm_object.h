//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type */
#define SMMNODE_TYPE_LECTURE        0
#define SMMNODE_TYPE_RESTAURANT     1
#define SMMNODE_TYPE_LABORATORY     2
#define SMMNODE_TYPE_HOME           3
#define SMMNODE_TYPE_GOTOLAB        4
#define SMMNODE_TYPE_FOODCHANCE     5
#define SMMNODE_TYPE_FESTIVAL       6

/* grade */
#define SMMNODE_GRADE_APLUS         0
#define SMMNODE_GRADE_AZERO         1
#define SMMNODE_GRADE_AMINU         2
#define SMMNODE_GRADE_BPLUS         3
#define SMMNODE_GRADE_BZERO         4
#define SMMNODE_GRADE_BMINU         5
#define SMMNODE_GRADE_CPLUS         6
#define SMMNODE_GRADE_CZERO         7
#define SMMNODE_GRADE_CMINU         8
#define SMMNODE_MAX_GRADE           9


//object generation (node, food card, festival card and grade share one structure)
void* smmObj_genNodeGradeObj(char* name, int type, int credit, int energy, int grade);
void* smmObj_genFoodObj(char* name, int energy);
void* smmObj_genFestivalObj(char* mission);

//member retrieving
char* smmObj_getNodeGradeName(void* ptr);
int smmObj_getNodeGradeType(void* ptr);
int smmObj_getNodeGradeCredit(void* ptr);
int smmObj_getNodeGradeEnergy(void* ptr);
int smmObj_getNodeGradeGrade(void* ptr);

//element to string / value
char* smmObj_getTypeName(int type);
char* smmObj_getGradeName(int grade);
float smmObj_getGradePoint(int grade);

#endif /* smm_object_h */
