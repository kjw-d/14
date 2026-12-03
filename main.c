//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;
static int player_nr;
static int lab_pos = -1;    //실험실 노드의 위치 (보드 파일에서 처음 나오는 실험실)


//플레이어 상태 (구조체 정의는 smm_object.c에서만 하므로 항목별 배열로 관리, 플레이어 수 입력 후 동적 할당)
static char (*player_name)[MAX_CHARNAME];   //이름
static int* player_credit;                  //누적 학점
static int* player_energy;                  //현재 에너지
static int* player_position;                //현재 위치 (노드 번호)
static int* player_isGraduate;              //졸업 여부 (1 : 졸업)
static int* player_inExperiment;            //실험중 상태 (1 : 실험중, 0 : 아님)
static int* player_expThreshold;            //실험 성공 기준값


//function prototypes
int allocPlayers(int n); //allocate player status arrays for n players (0 : succeeded, -1 : failed)
void freePlayers(void); //free player status arrays
int isGraduated(void); //check if any player is graduated
void generatePlayers(int n, int initEnergy); //generate a new player
void printGrades(int player_no); //print grade history of the player
void goForward(int player_no, int step); //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void); //print all player status at the beginning of each turn
float calcAverageGrade(int player_no); //calculate average grade of the player
void* findGrade(int player_no, char* lectureName); //find the grade from the player's grade history
int rolldie(int player_no); //roll a die (returns 0 if the user wants to quit)
void tryExperiment(int player_no, int die_result); //experiment trial at the laboratory
void actionNode(int player_no); //action code when a player stays at a node


//플레이어 수만큼 상태 배열 할당 (성공 0, 실패 -1)
int allocPlayers(int n)
{
    player_name = malloc(n * sizeof(*player_name));
    player_credit = (int*)malloc(n * sizeof(int));
    player_energy = (int*)malloc(n * sizeof(int));
    player_position = (int*)malloc(n * sizeof(int));
    player_isGraduate = (int*)malloc(n * sizeof(int));
    player_inExperiment = (int*)malloc(n * sizeof(int));
    player_expThreshold = (int*)malloc(n * sizeof(int));

    if (player_name == NULL || player_credit == NULL || player_energy == NULL ||
        player_position == NULL || player_isGraduate == NULL ||
        player_inExperiment == NULL || player_expThreshold == NULL)
    {
        freePlayers();
        return -1;
    }

    return 0;
}

//플레이어 상태 배열 해제 (free(NULL)은 아무 일도 하지 않으므로 일부만 할당된 경우도 안전)
void freePlayers(void)
{
    free(player_name);
    free(player_credit);
    free(player_energy);
    free(player_position);
    free(player_isGraduate);
    free(player_inExperiment);
    free(player_expThreshold);

    player_name = NULL;
    player_credit = NULL;
    player_energy = NULL;
    player_position = NULL;
    player_isGraduate = NULL;
    player_inExperiment = NULL;
    player_expThreshold = NULL;
}


//졸업한 플레이어가 있으면 그 번호, 없으면 -1
int isGraduated(void)
{
    int i;
    for (i=0;i<player_nr;i++)
    {
        if (player_isGraduate[i])
            return i;
    }
    return -1;
}


//버퍼에 남은 입력을 줄 끝까지 비움 (fflush(stdin)은 Windows에서만 동작하므로 대신 사용)
void flushInput(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

//한 줄을 입력받아 첫 글자를 반환 (엔터만 치면 '\n')
int getInputChar(void)
{
    int c = getchar();
    if (c == EOF)
        exit(0);
    if (c != '\n')
        flushInput();
    return c;
}


void generatePlayers(int n, int initEnergy)
{
    int i;

    for (i=0;i<n;i++)
    {
        printf("Input player %i's name: ", i+1);
        if (scanf("%199s", player_name[i]) != 1)
            exit(0);
        flushInput();

        player_credit[i] = 0;
        player_energy[i] = initEnergy;
        player_position[i] = 0;
        player_isGraduate[i] = 0;
        player_inExperiment[i] = 0;
        player_expThreshold[i] = 0;
    }
}


void printPlayerStatus(void)
{
    int i;

    printf("\n========================== PLAYER STATUS ==========================\n");
    for (i=0;i<player_nr;i++)
    {
        printf("%s : credit %i, energy %i, position %i (%s)%s\n",
               player_name[i],
               player_credit[i],
               player_energy[i],
               player_position[i],
               smmObj_getNodeGradeName(smmdb_getData(LISTNO_NODE, player_position[i])),
               player_inExperiment[i] ? " [in experiment]" : "");
    }
    printf("===================================================================\n");
}


//평균 평점 계산 (학점 가중 평균, 4.3 만점). 수강 과목이 없으면 0
float calcAverageGrade(int player_no)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player_no);
    int creditSum = 0;
    float pointSum = 0;

    for (i=0;i<len;i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player_no, i);
        int credit = smmObj_getNodeGradeCredit(gradePtr);

        creditSum += credit;
        pointSum += credit * smmObj_getGradePoint(smmObj_getNodeGradeGrade(gradePtr));
    }

    if (creditSum == 0)
        return 0;

    return pointSum / creditSum;
}


//수강 이력 출력
void printGrades(int player_no)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player_no);

    printf("\n------ %s's grades ------\n", player_name[player_no]);
    for (i=0;i<len;i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player_no, i);
        printf("%s (credit %i) : %s\n",
               smmObj_getNodeGradeName(gradePtr),
               smmObj_getNodeGradeCredit(gradePtr),
               smmObj_getGradeName(smmObj_getNodeGradeGrade(gradePtr)));
    }
    if (len == 0)
        printf("(no lecture taken yet)\n");
    else
        printf("total credit : %i, average grade : %.2f / 4.3\n",
               player_credit[player_no], calcAverageGrade(player_no));
    printf("-------------------------\n");
}


//수강 이력에서 강의를 찾음 (없으면 NULL)
void* findGrade(int player_no, char* lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player_no);

    for (i=0;i<len;i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player_no, i);
        if (strcmp(smmObj_getNodeGradeName(gradePtr), lectureName) == 0)
            return gradePtr;
    }

    return NULL;
}


//step 칸 이동하며 지나는 노드 이름을 모두 출력. 집을 지나면 에너지 보충, 졸업 조건이면 집에서 멈춤
void goForward(int player_no, int step)
{
    int i;
    int homeCharge = 0;

    printf("%s : %s", player_name[player_no],
           smmObj_getNodeGradeName(smmdb_getData(LISTNO_NODE, player_position[player_no])));

    for (i=0;i<step;i++)
    {
        //마지막 노드의 다음은 첫 번째 노드(집)
        player_position[player_no] = (player_position[player_no] + 1) % board_nr;
        printf(" -> %s", smmObj_getNodeGradeName(smmdb_getData(LISTNO_NODE, player_position[player_no])));

        if (player_position[player_no] == 0)
        {
            //집 : 지나가는 순간 보충 에너지만큼 더해짐
            homeCharge += smmObj_getNodeGradeEnergy(smmdb_getData(LISTNO_NODE, 0));

            //졸업 학점 이상 + 집으로 이동 -> 게임 즉시 종료
            if (player_credit[player_no] >= GRADUATE_CREDIT)
            {
                player_isGraduate[player_no] = 1;
                break;
            }
        }
    }
    printf("\n");

    if (homeCharge > 0)
    {
        player_energy[player_no] += homeCharge;
        printf(" -> passed home! energy +%i (now %i)\n", homeCharge, player_energy[player_no]);
    }
}


int rolldie(int player_no)
{
    int c;

    while (1)
    {
        printf("\n[%s's turn] Press Enter to roll a die (g : see grades, q : quit) : ", player_name[player_no]);
        c = getInputChar();

        if (c == 'q')
            return 0;
        if (c == 'g')
        {
            printGrades(player_no);
            continue;
        }
        break;
    }

    return (rand()%MAX_DIE + 1);
}


//실험 시도 : 기준값 이상이 나오면 실험 종료, 아니면 실험실에 머무름 (시도마다 에너지 소요, 음수 가능)
void tryExperiment(int player_no, int die_result)
{
    void* labPtr = smmdb_getData(LISTNO_NODE, lab_pos);
    int cost = smmObj_getNodeGradeEnergy(labPtr);

    player_energy[player_no] -= cost;
    printf(" -> experiment at %s : die %i (need %i or more), energy -%i (now %i)\n",
           smmObj_getNodeGradeName(labPtr), die_result, player_expThreshold[player_no],
           cost, player_energy[player_no]);

    if (die_result >= player_expThreshold[player_no])
    {
        player_inExperiment[player_no] = 0;
        printf(" -> experiment succeeded! %s can move from the next turn.\n", player_name[player_no]);
    }
    else
    {
        printf(" -> experiment failed... %s stays at the laboratory.\n", player_name[player_no]);
    }
}


//action code when a player stays at a node
void actionNode(int player_no)
{
    void* nodePtr = smmdb_getData(LISTNO_NODE, player_position[player_no]);
    int type = smmObj_getNodeGradeType(nodePtr);
    char* name = smmObj_getNodeGradeName(nodePtr);
    int credit = smmObj_getNodeGradeCredit(nodePtr);
    int energy = smmObj_getNodeGradeEnergy(nodePtr);

    printf(" -> arrived at %s (%s)\n", name, smmObj_getTypeName(type));

    switch(type)
    {
        //강의 : 에너지가 충분하고 처음 듣는 강의면 수강/드랍 선택
        case SMMNODE_TYPE_LECTURE:
        {
            int c;

            if (findGrade(player_no, name) != NULL)
            {
                printf(" -> already taken this lecture.\n");
                break;
            }
            if (player_energy[player_no] < energy)
            {
                printf(" -> not enough energy to take this lecture (current %i, needed %i)\n",
                       player_energy[player_no], energy);
                break;
            }

            do
            {
                printf(" -> take the lecture? (credit %i, energy %i) [t: take / d: drop] : ", credit, energy);
                c = getInputChar();
            }
            while (c != 't' && c != 'd');

            if (c == 't')
            {
                int grade = rand() % SMMNODE_MAX_GRADE;
                void* gradePtr = smmObj_genNodeGradeObj(name, type, credit, energy, grade);
                smmdb_addTail(LISTNO_OFFSET_GRADE + player_no, gradePtr);

                player_credit[player_no] += credit;
                player_energy[player_no] -= energy;
                printf(" -> took %s : grade %s (credit +%i, energy -%i)\n",
                       name, smmObj_getGradeName(grade), credit, energy);
            }
            else
            {
                printf(" -> dropped %s.\n", name);
            }
            break;
        }

        //식당 : 보충 에너지만큼 더해짐
        case SMMNODE_TYPE_RESTAURANT:
            player_energy[player_no] += energy;
            printf(" -> energy +%i (now %i)\n", energy, player_energy[player_no]);
            break;

        //실험실 : 단순히 머무르는 것으로는 실험중 상태가 되지 않음
        case SMMNODE_TYPE_LABORATORY:
            printf(" -> just visiting the laboratory.\n");
            break;

        //집 : 에너지는 지나가는 순간 goForward()에서 보충됨
        case SMMNODE_TYPE_HOME:
            break;

        //실험 : 실험중 상태로 전환되면서 실험실로 이동 (성공 기준값은 주사위 눈 범위에서 랜덤)
        case SMMNODE_TYPE_GOTOLAB:
            if (lab_pos < 0)
            {
                printf(" -> [WARNING] there is no laboratory on the board.\n");
                break;
            }
            player_inExperiment[player_no] = 1;
            player_expThreshold[player_no] = rand()%MAX_DIE + 1;
            player_position[player_no] = lab_pos;
            printf(" -> experiment time! move to %s (need %i or more to finish)\n",
                   smmObj_getNodeGradeName(smmdb_getData(LISTNO_NODE, lab_pos)),
                   player_expThreshold[player_no]);
            break;

        //보충 찬스 : 음식카드를 한 장 랜덤으로 골라 보충 에너지를 더함
        case SMMNODE_TYPE_FOODCHANCE:
        {
            void* foodPtr = smmdb_getData(LISTNO_FOODCARD, rand()%food_nr);
            int foodEnergy = smmObj_getNodeGradeEnergy(foodPtr);

            player_energy[player_no] += foodEnergy;
            printf(" -> food card : %s! energy %+i (now %i)\n",
                   smmObj_getNodeGradeName(foodPtr), foodEnergy, player_energy[player_no]);
            break;
        }

        //축제 : 축제카드를 한 장 랜덤으로 골라 미션 수행
        case SMMNODE_TYPE_FESTIVAL:
        {
            void* festPtr = smmdb_getData(LISTNO_FESTCARD, rand()%festival_nr);

            printf(" -> festival mission : %s\n", smmObj_getNodeGradeName(festPtr));
            printf("    press Enter when the mission is done...");
            getInputChar();
            break;
        }

        default:
            break;
    }
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;
    int i;
    int winner;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand(time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (4 == fscanf(fp, "%199s %d %d %d", name, &type, &credit, &energy)) //read a node parameter set (%d : decimal only, %i reads "08" as octal)
    {
        void* nodePtr;
        //store the parameter set
        nodePtr = smmObj_genNodeGradeObj(name, type, credit, energy, 0);
        smmdb_addTail(LISTNO_NODE, nodePtr);
    }
    fclose(fp);
    board_nr = smmdb_len(LISTNO_NODE);
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr == 0)
    {
        printf("[ERROR] no board node is read from %s.\n", BOARDFILEPATH);
        return -1;
    }
    if (smmObj_getNodeGradeType(smmdb_getData(LISTNO_NODE, 0)) != SMMNODE_TYPE_HOME)
    {
        printf("[WARNING] the first node is not home!\n");
    }

    //실험실 위치 찾기
    for (i=0;i<board_nr;i++)
    {
        if (smmObj_getNodeGradeType(smmdb_getData(LISTNO_NODE, i)) == SMMNODE_TYPE_LABORATORY)
        {
            lab_pos = i;
            break;
        }
    }


    //1-2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (2 == fscanf(fp, "%199s %d", name, &energy)) //read a food parameter set
    {
        //store the parameter set
        smmdb_addTail(LISTNO_FOODCARD, smmObj_genFoodObj(name, energy));
    }
    fclose(fp);
    food_nr = smmdb_len(LISTNO_FOODCARD);
    printf("Total number of food cards : %i\n", food_nr);

    if (food_nr == 0)
    {
        printf("[ERROR] no food card is read from %s.\n", FOODFILEPATH);
        return -1;
    }


    //1-3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (1 == fscanf(fp, "%199s", name)) //read a festival card string
    {
        //store the parameter set
        smmdb_addTail(LISTNO_FESTCARD, smmObj_genFestivalObj(name));
    }
    fclose(fp);
    festival_nr = smmdb_len(LISTNO_FESTCARD);
    printf("Total number of festival cards : %i\n", festival_nr);

    if (festival_nr == 0)
    {
        printf("[ERROR] no festival card is read from %s.\n", FESTFILEPATH);
        return -1;
    }


    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        //input player number to player_nr
        printf("Input player no.(1~%i): ", MAX_PLAYER);
        if (scanf("%d", &player_nr) != 1)
        {
            if (feof(stdin))
                return -1;
            player_nr = 0;
        }
        flushInput();
    }
    while (player_nr <= 0 || player_nr > MAX_PLAYER);    //상한 : smm_database.c의 수강 이력 리스트 개수

    //입력받은 플레이어 수만큼 메모리 할당
    if (allocPlayers(player_nr) != 0)
    {
        printf("[ERROR] failed to allocate memory for %i players.\n", player_nr);
        return -1;
    }

    //초기 에너지 = 집(첫 번째 노드)의 에너지 값
    generatePlayers(player_nr, smmObj_getNodeGradeEnergy(smmdb_getData(LISTNO_NODE, 0)));


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() < 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();

        //4-2. die rolling
        die_result = rolldie(turn);
        if (die_result == 0)
        {
            printf("Game is terminated by user.\n");
            break;
        }
        printf(" --> die result : %i\n", die_result);

        if (player_inExperiment[turn])
        {
            //실험중 : 주사위로 실험 시도 (이동하지 않음)
            tryExperiment(turn, die_result);
        }
        else
        {
            //4-3. go forward
            goForward(turn, die_result);

            //4-4. take action at the destination node of the board (졸업으로 끝나면 생략)
            if (!player_isGraduate[turn])
                actionNode(turn);
        }

        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }


    //5. game end : 졸업한 플레이어의 수강 강의 이름, 학점, 성적 출력 ----------------------------------------------
    winner = isGraduated();
    if (winner >= 0)
    {
        printf("\n\n*******************************************************************\n");
        printf("  %s graduated with %i credits! GAME OVER\n", player_name[winner], player_credit[winner]);
        printf("*******************************************************************\n");
        printGrades(winner);
    }

    freePlayers();

    return 0;
}
