#include<unistd.h>
#include<sys/types.h>
#include<sys/wait.h>
#include<stdbool.h>
#include<string.h>
#include<stdio.h>
#include<stdlib.h>
#include<pthread.h>
#include<raylib.h>
#define HEIGHT 600
#define WIDTH 800

typedef enum state{TITLE,PLAY,END}state;
typedef enum hSpd{ LEFT = -1, RIGHT = 1 }hSpd;
typedef enum vSpd{ UP = -1, DOWN = 1 }vSpd;

typedef struct 
{
    Rectangle hitbox;
    Color col;
    int length;
    int height;
    int x;
    int y;
    Color hcol;
    int speed;
} paddle;

typedef struct
{
    Rectangle hitbox;
    Color col;
    int x;
    int y;
    float rad;
    Color hcol;
    enum hSpd h;
    enum vSpd v;
    int speed;
    int score1;
    int score2;
} ball;

void setBall(ball *b,float rad,Color c,int x,int y,enum hSpd h, enum vSpd v,Color hcol,int speed)
{
    b->hitbox=(Rectangle){ x - rad, y - rad, rad * 2, rad * 2 };
    b->col=c;
    b->x=x;
    b->y=y;
    b->h=h;
    b->v=v;
    b->rad=rad;
    b->hcol=hcol;
    b->score1=0;
    b->score2=0;
    b->speed=speed;
}

void moveBall(ball *b)
{
    b->x += b->h * b->speed;
    b->y += b->v * b->speed;
    b->hitbox.x = b->x - b->rad;
    b->hitbox.y = b->y - b->rad;
}

void checkScreenballcollision(ball *b)
{
    if(b->x<=10)
    {
        b->h=RIGHT;
    }
    else if(b->x>=790)
    {
        b->h=LEFT;
    }

    if(b->y<=10)
    {
        b->v=DOWN;
    }
    else if(b->y>=590)
    {
        b->v=UP;
    }
}

void printBall(ball *b)
{
    DrawCircle(b->x,b->y,b->rad,b->col);
    //DrawRectangleLinesEx(b->hitbox, 2, b->hcol);
}

void setPaddle(paddle *p,Color col,int l, int h,int x, int y, Color hcol,int speed)
{
    p->col=col;
    p->height=h;
    p->length=l;
    p->x=x;
    p->y=y;
    p->hitbox=(Rectangle){ p->x, p->y,p->length,p->height };
    p->hcol=hcol;
    p->speed=speed;
}

void movePaddle(paddle *p1, paddle *p2)
{
    //player1
    if(IsKeyDown(KEY_UP) && p2->y > 0) 
    {
        p2->y -= p2->speed;
    }
    if(IsKeyDown(KEY_DOWN) && p2->y + p2->height < HEIGHT) 
    {
        p2->y += p2->speed;
    }

    //player2
    if(IsKeyDown(KEY_W) && p1->y > 0) 
    {
        p1->y -= p1->speed;
    }
    if(IsKeyDown(KEY_S) && p1->y + p1->height < HEIGHT) 
    {
        p1->y += p1->speed;
    }

    //move hitbox
    p1->hitbox.y = p1->y;
    p2->hitbox.y = p2->y;
}


void printPaddle(paddle p)
{
    DrawRectangle(p.x,p.y,p.length,p.height,p.col);
    //DrawRectangleLinesEx(p.hitbox,2,p.hcol);

}

void checkPaddleballcollision(ball *b, paddle left, paddle right) 
{
    if (CheckCollisionRecs(b->hitbox, left.hitbox)) 
    {
        b->h = RIGHT;
        b->speed++;
    } else if (CheckCollisionRecs(b->hitbox, right.hitbox)) 
    {
        b->h = LEFT;
        b->speed++;
    }
}

void printCentreline()
{
    int dotHeight = 10;
    int spacing = 10;
    int xPos = WIDTH / 2 - 2;

    for (int y = 0; y < HEIGHT; y += dotHeight + spacing)
    {
        DrawRectangle(xPos, y, 4, dotHeight, WHITE);
    }
}

void resetBall(ball *b)
{
    b->x = WIDTH / 2;
    b->y = HEIGHT / 2;
    b->hitbox.x = b->x - b->rad;
    b->hitbox.y = b->y - b->rad;
    
    srand(time(NULL));
    
    if(rand()%2==0)
    {
        b->h=LEFT;
    }
    else
    {
        b->h=RIGHT;
    }

    if(rand()%2==0)
    {
        b->v=UP;
    }
    else
    {
        b->v=DOWN;
    }

    b->speed=2;
}

void checkScore(ball*b)
{
    if(b->x<=20)
    {
        b->score2++;
        resetBall(b);
    }
    else if(b->x>=780)
    {
        b->score1++;
        resetBall(b);
    }
}

void printScore(ball b)
{
    char print[5];

    //p1 score
    sprintf(print, "%d", b.score1);
    DrawText(print, WIDTH / 4 - MeasureText(print, 30) / 2, 50, 30, WHITE);

    //p2 score
    sprintf(print, "%d", b.score2);
    DrawText(print, 3 * WIDTH / 4 - MeasureText(print, 30) / 2, 50, 30, WHITE);
}

void checkWin(ball b,char *winner,enum state*s)
{
    if(b.score1==10)
    {
        sprintf(winner,"Player 1 wins!");
        (*s)=END;
    }
    else if(b.score2==10)
    {
        sprintf(winner,"Player 2 wins!");
        (*s)=END;
    }
}

ball myBall;
paddle p1, p2;
int running = 1;
pthread_mutex_t lock;

void* updateBall(void* arg)
{
    while(running)
    {
        pthread_mutex_lock(&lock);
        moveBall(&myBall);
        checkScore(&myBall);
        checkScreenballcollision(&myBall);
        checkPaddleballcollision(&myBall,p1,p2);
        pthread_mutex_unlock(&lock);
        usleep(16000);
    }
    return NULL;
}

void* updatePaddle(void* arg)
{
    while(running)
    {
        pthread_mutex_lock(&lock);
        movePaddle(&p1, &p2);
        pthread_mutex_unlock(&lock);
        usleep(16000);
    }
    return NULL;
}

int main(void)
{
    InitWindow(WIDTH, HEIGHT, "Pong2");
    InitAudioDevice();
    SetTargetFPS(60);
    enum state s = TITLE;

    setBall(&myBall, 15, WHITE, WIDTH / 2, HEIGHT / 2, RIGHT, DOWN, BLANK,2);
    setPaddle(&p1, WHITE, 15, 150, 50, HEIGHT / 2 - 50, BLANK,6);
    setPaddle(&p2, WHITE, 15, 150, WIDTH - 60, HEIGHT / 2 - 50, BLANK,6);

    pthread_t ballCalculation, paddleCalculation;
    pthread_mutex_init(&lock, NULL);
    pthread_create(&ballCalculation, NULL, updateBall, NULL);
    pthread_create(&paddleCalculation, NULL, updatePaddle, NULL);

    char winner[20];
    Texture2D background = LoadTexture("bg.jpg");
    Music music = LoadMusicStream("song18.wav");
    PlayMusicStream(music);

    while (!WindowShouldClose())
    {
        UpdateMusicStream(music);
        if(s==TITLE)
        {
            if(IsKeyPressed(KEY_SPACE))
            {
                s=PLAY;
            }
        }
        else if(s==END)
        {
            if(IsKeyPressed(KEY_SPACE))
            {
                s=TITLE;
                myBall.score1 = 0;
                myBall.score2 = 0;
                resetBall(&myBall);
            }
        }
        pthread_mutex_lock(&lock);
        checkWin(myBall,winner,&s);
        pthread_mutex_unlock(&lock);

        BeginDrawing();
        DrawTexture(background, 0, 0, WHITE);
        if(s==TITLE)
        {
            ClearBackground(BLACK);
            if ((int)(GetTime() * 2) % 2 == 0)
            {
                DrawText("Press SPACE to play!", WIDTH / 2 - MeasureText("Press SPACE to play!", 50) / 2, HEIGHT / 2, 50, PURPLE);
            }
        }
        else if(s==PLAY)
        {
            ClearBackground(BLACK);
            pthread_mutex_lock(&lock);
            printBall(&myBall);
            printPaddle(p1);
            printPaddle(p2);
            pthread_mutex_unlock(&lock);
            printCentreline();
            printScore(myBall);
        }
        else if(s==END)
        {
            ClearBackground(BLACK);
            if ((int)(GetTime() * 2) % 2 == 0)
            {
                DrawText(winner, WIDTH / 2 - MeasureText(winner, 50) / 2, HEIGHT / 2, 50, PURPLE);
            }
        }
        EndDrawing();
    }

    running = 0;
    pthread_join(ballCalculation, NULL);
    pthread_join(paddleCalculation, NULL);
    pthread_mutex_destroy(&lock);

    UnloadMusicStream(music);
    UnloadTexture(background);
    CloseWindow();
    return 0;
}
