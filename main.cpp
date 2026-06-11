#include <GL/glut.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <windows.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>

const int WIDTH = 640, HEIGHT = 480;
const float BASE_GRAVITY = -0.15f;
const float BASE_SCROLL_SPEED = 2.5f;
const float MOVE_SPEED = 5.0f;
const float JUMP_FORCE = 5.0f;
const float ballRadius = 14.0f;
const float FRICTION = 0.96f;
const float platformHeight = 12.0f;
const float PLATFORM_SPACING = 100.0f;

#define MAX_PLATFORMS 30

int level = 1, score = 0, highScore = 0, gameOver = 0, soundOn = 1, isPaused = 0, menuState = 1;
bool keyLeft = false, keyRight = false, isGrounded = false;
float ballX = WIDTH/2, ballY = 0;
float ballVX = 0, ballVY = 0, ballAngle = 0;
float camY = 0;

int speedMode = 1;
float currentGravity = BASE_GRAVITY;
float currentScrollSpeed = BASE_SCROLL_SPEED;

typedef struct {
    float x, y, w;
    bool foodPresent, obstaclePresent, active;
} Platform;
Platform platforms[MAX_PLATFORMS];
int platformCount = 0;
float nextPlatformY = 0;

void drawString(void* f, const char* s, float x, float y) {
    glRasterPos2f(x, y);
    for (int i = 0; s[i]; i++) glutBitmapCharacter(f, s[i]);
}

void playStartSound() {
    if(soundOn) PlaySoundA("rollingbal.wav", NULL, SND_ASYNC | SND_FILENAME | SND_LOOP);
}
void playGameOverSound() {
    if(soundOn) { PlaySoundA(NULL, NULL, 0); PlaySoundA("hit.wav", NULL, SND_ASYNC | SND_FILENAME); }
}
void stopSound() { PlaySoundA(NULL, NULL, 0); }

void checkHi() {
    if (score > highScore) {
        highScore = score;
    }
}

void applySpeed() {
    float gravityMul, scrollMul;
    switch(speedMode) {
        case 0: gravityMul = 0.67f; scrollMul = 0.6f;  break;
        case 1: gravityMul = 1.0f;  scrollMul = 1.0f;  break;
        case 2: gravityMul = 1.67f; scrollMul = 1.4f;  break;
        default: gravityMul = 1.0f; scrollMul = 1.0f;
    }
    currentGravity     = BASE_GRAVITY      * gravityMul;
    currentScrollSpeed = BASE_SCROLL_SPEED * scrollMul;
}

void generatePlatform() {
    if (platformCount >= MAX_PLATFORMS) return;

    Platform p;
    p.active = true;

    int minW = 70;
    int maxW = 130;

    p.w = minW + rand() % (maxW - minW);
    p.x = rand() % (int)(WIDTH - p.w);
    p.y = nextPlatformY;

    p.foodPresent = false;
    p.obstaclePresent = false;

    if(level >= 2 && p.w > 90) {
        if(rand()%100 < 25)
            p.obstaclePresent = true;
    }

    if(!p.obstaclePresent) {
        if(rand()%100 < 40)
            p.foodPresent = true;
    }

    platforms[platformCount++] = p;
}

void buildLevel() {
    platformCount = 0;
    nextPlatformY = 50.0f;
    generatePlatform();
    if (platformCount > 0) platforms[0].obstaclePresent = false;
    for (int i = 1; i < 15; i++) {
        nextPlatformY += PLATFORM_SPACING;
        generatePlatform();
    }
    nextPlatformY = -PLATFORM_SPACING;
}

void resetGame() {
    applySpeed();
    buildLevel();
    ballY = platforms[0].y + platformHeight + ballRadius;
    ballX = platforms[0].x + platforms[0].w / 2.0f;
    ballVX = ballVY = ballAngle = 0;
    isGrounded = true;
    score = 0;
    gameOver = 0;
    isPaused = 0;
    keyLeft = keyRight = false;
    camY = 0;
}

void myInit() {
    glClearColor(0.08f, 0.0f, 0.18f, 1);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WIDTH, 0, HEIGHT);
    srand((unsigned)time(NULL));
    applySpeed();
    resetGame();
}

void circle(float x, float y, float r, int step) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= 360; i += step) {
        float a = i * 3.14159f / 180;
        glVertex2f(x + r * cosf(a), y + r * sinf(a));
    }
    glEnd();
}

void drawBall(float x, float y, float angle) {
    glColor3f(1, 0, 0);
    circle(x, y, ballRadius, 6);
    float r = angle * 3.14159f / 180;
    glColor3f(0.5f, 0, 0);
    glLineWidth(2.5f);
    glBegin(GL_LINES);
    glVertex2f(x + ballRadius * cosf(r),           y + ballRadius * sinf(r));
    glVertex2f(x - ballRadius * cosf(r),           y - ballRadius * sinf(r));
    glVertex2f(x + ballRadius * cosf(r + 1.5708f), y + ballRadius * sinf(r + 1.5708f));
    glVertex2f(x - ballRadius * cosf(r + 1.5708f), y - ballRadius * sinf(r + 1.5708f));
    glEnd();
    glLineWidth(1);
}

void drawPlatform(Platform& p) {
    float sx = p.x, sy = p.y;
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_QUADS);
    glVertex2f(sx+4, sy-4);             glVertex2f(sx+p.w+4, sy-4);
    glVertex2f(sx+p.w+4, sy+platformHeight-4); glVertex2f(sx+4, sy+platformHeight-4);
    glEnd();
    glBegin(GL_QUADS);
    glColor3f(0.2f, 0.6f, 1);
    glVertex2f(sx, sy);                 glVertex2f(sx+p.w, sy);
    glColor3f(0.5f, 0.85f, 1);
    glVertex2f(sx+p.w, sy+platformHeight); glVertex2f(sx, sy+platformHeight);
    glEnd();
    glColor3f(0.8f, 0.95f, 1);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    glVertex2f(sx+2, sy+platformHeight); glVertex2f(sx+p.w-2, sy+platformHeight);
    glEnd();
    glLineWidth(1);
}

void drawFood(float sx, float sy) {
    glColor3f(0, 0.8f, 0);    circle(sx, sy, 8, 10);
    glColor3f(0.6f, 1, 0.4f); circle(sx, sy, 4, 10);
}

void drawObstacle(float sx, float sy, float w) {
    glColor3f(0.85f, 0.1f, 0.1f);
    glBegin(GL_QUADS);
    glVertex2f(sx,sy); glVertex2f(sx+w,sy);
    glVertex2f(sx+w,sy+10); glVertex2f(sx,sy+10);
    glEnd();
    int spikes = (int)(w/14); if(spikes<1) spikes=1;
    float seg = w/spikes;
    glColor3f(1, 0.4f, 0);
    glBegin(GL_TRIANGLES);
    for (int i=0; i<spikes; i++) {
        float bx = sx+i*seg;
        glVertex2f(bx,sy+10); glVertex2f(bx+seg,sy+10); glVertex2f(bx+seg/2,sy+24);
    }
    glEnd();
}

void drawBackground() {
    glColor3f(1,1,1);
    glPointSize(1.5f);
    srand(42);
    glBegin(GL_POINTS);
    for (int i=0; i<80; i++) glVertex2f(rand()%WIDTH, rand()%HEIGHT);
    glEnd();
    glPointSize(1);
    srand((unsigned)time(NULL));
}

void myDisplay() {
    glClear(GL_COLOR_BUFFER_BIT);

    if (menuState == 1) {
        glColor3f(1,0.3f,0.3f);
        drawString(GLUT_BITMAP_TIMES_ROMAN_24,"ROLLING BALL", WIDTH/2-100, HEIGHT-60);
        glColor3f(1,1,1);
        drawString(GLUT_BITMAP_HELVETICA_18,"1.  New Game",   WIDTH/2-70, HEIGHT-130);
        drawString(GLUT_BITMAP_HELVETICA_18,"2.  Level",      WIDTH/2-70, HEIGHT-170);
        drawString(GLUT_BITMAP_HELVETICA_18,"3.  High Score", WIDTH/2-70, HEIGHT-210);
        glColor3f(soundOn?0.3f:1, soundOn?1:0.3f, 0.3f);
        drawString(GLUT_BITMAP_HELVETICA_18, soundOn?"4.  Sound: ON":"4.  Sound: OFF", WIDTH/2-70, HEIGHT-250);
        glColor3f(1,1,1);
        drawString(GLUT_BITMAP_HELVETICA_18,"5.  About",      WIDTH/2-70, HEIGHT-290);
        drawString(GLUT_BITMAP_HELVETICA_18,"6.  Exit",       WIDTH/2-70, HEIGHT-330);
        glColor3f(0.6f,0.6f,0.9f);
        drawString(GLUT_BITMAP_HELVETICA_12,"LEFT/RIGHT = move    UP = jump", WIDTH/2-120, 18);
    }
    else if (menuState == 3) {
        char l[40]; sprintf(l,"Current Level: %d", level);
        glColor3f(0.4f,0.8f,1);
        drawString(GLUT_BITMAP_TIMES_ROMAN_24,"SELECT LEVEL", WIDTH/2-85, HEIGHT-80);
        glColor3f(1,1,1);
        drawString(GLUT_BITMAP_HELVETICA_18, l,           WIDTH/2-85, HEIGHT-160);
        drawString(GLUT_BITMAP_HELVETICA_18,"Press 1 - 5", WIDTH/2-55, HEIGHT-220);
        glColor3f(0.6f,0.6f,0.6f);
        drawString(GLUT_BITMAP_HELVETICA_18,"B = Back",    WIDTH/2-40, HEIGHT-310);
    }
    else if (menuState == 4) {
        char h[30]; sprintf(h,"%d", highScore);
        glColor3f(1,0.85f,0);
        drawString(GLUT_BITMAP_TIMES_ROMAN_24,"HIGH SCORE", WIDTH/2-75, HEIGHT-100);
        glColor3f(1,1,1);
        drawString(GLUT_BITMAP_TIMES_ROMAN_24, h, WIDTH/2-20, HEIGHT-200);
        glColor3f(0.6f,0.6f,0.6f);
        drawString(GLUT_BITMAP_HELVETICA_18,"B = Back", WIDTH/2-40, HEIGHT-310);
    }
    else if (menuState == 5) {
        glColor3f(1,0.5f,0.2f);
        drawString(GLUT_BITMAP_TIMES_ROMAN_24,"ABOUT", WIDTH/2-45, HEIGHT-60);
        glColor3f(0.9f,0.9f,1);
        drawString(GLUT_BITMAP_HELVETICA_18,"Platforms scroll UPWARD continuously.",   WIDTH/2-185, HEIGHT-130);
        drawString(GLUT_BITMAP_HELVETICA_18,"Jump between platforms to stay alive.",    WIDTH/2-175, HEIGHT-168);
        drawString(GLUT_BITMAP_HELVETICA_18,"Touch the TOP border   -> Game Over.",     WIDTH/2-175, HEIGHT-206);
        drawString(GLUT_BITMAP_HELVETICA_18,"Fall off the BOTTOM    -> Game Over.",     WIDTH/2-175, HEIGHT-244);
        drawString(GLUT_BITMAP_HELVETICA_18,"Green food = +5 pts.  Red spikes = dead.", WIDTH/2-195, HEIGHT-282);
        glColor3f(0.7f,0.7f,0.9f);
        drawString(GLUT_BITMAP_HELVETICA_12,"Controls: LEFT/RIGHT = move, UP = jump",  WIDTH/2-160, HEIGHT-360);
        glColor3f(0.6f,0.6f,0.6f);
        drawString(GLUT_BITMAP_HELVETICA_18,"B = Back", WIDTH/2-40, HEIGHT-420);
    }
    else if (menuState == 2) {
        drawBackground();
        for (int i = 0; i < platformCount; i++) {
            Platform& p = platforms[i];
            if (!p.active) continue;
            drawPlatform(p);
            if (p.foodPresent)     drawFood    (p.x + p.w/2, p.y + platformHeight + 10);
            if (p.obstaclePresent) drawObstacle(p.x, p.y + platformHeight, p.w);
        }
        drawBall(ballX, ballY, ballAngle);

        char hud[100];
        sprintf(hud,"Score: %d   Level: %d   Hi: %d  ", score, level, highScore);
        glColor3f(1,1,0);
        drawString(GLUT_BITMAP_HELVETICA_12, hud, 8, HEIGHT-18);
        glColor3f(1, 1, 0);
        drawString(GLUT_BITMAP_HELVETICA_18, isPaused?"[PAUSED]":"[P=Pause]", WIDTH-105, HEIGHT-18);

        if (gameOver) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glColor4f(0,0,0,0.55f);
            glBegin(GL_QUADS);
            glVertex2f(0,0); glVertex2f(WIDTH,0);
            glVertex2f(WIDTH,HEIGHT); glVertex2f(0,HEIGHT);
            glEnd();
            glDisable(GL_BLEND);

            char fs[50]; sprintf(fs,"Final Score: %d", score);
            glColor3f(1,0.15f,0.15f);
            drawString(GLUT_BITMAP_TIMES_ROMAN_24,"GAME OVER",             WIDTH/2-75, HEIGHT/2+20);
            glColor3f(1,1,1);
            drawString(GLUT_BITMAP_HELVETICA_18,"M = Menu  |  R = Retry", WIDTH/2-95, HEIGHT/2-25);
            drawString(GLUT_BITMAP_HELVETICA_18, fs,                       WIDTH/2-70, HEIGHT/2-60);
        }
    }
    glutSwapBuffers();
}

void update(int v) {
    if (menuState == 2 && !gameOver && !isPaused) {

        for (int i = 0; i < platformCount; i++) {
            platforms[i].y += currentScrollSpeed;
        }

        float lowestY = (float)HEIGHT;
        for (int i = 0; i < platformCount; i++) {
            if (platforms[i].y < lowestY) lowestY = platforms[i].y;
        }
        while (lowestY > -PLATFORM_SPACING && platformCount < MAX_PLATFORMS) {
            nextPlatformY = lowestY - PLATFORM_SPACING;
            generatePlatform();
            lowestY = nextPlatformY;
        }

        int alive = 0;
        for (int i = 0; i < platformCount; i++) {
            if (platforms[i].y <= HEIGHT + platformHeight) {
                if (i != alive) platforms[alive] = platforms[i];
                alive++;
            }
        }
        platformCount = alive;

        if (keyRight) {
            ballVX += MOVE_SPEED * 0.35f;
            if (ballVX >  MOVE_SPEED) ballVX =  MOVE_SPEED;
        } else if (keyLeft) {
            ballVX -= MOVE_SPEED * 0.35f;
            if (ballVX < -MOVE_SPEED) ballVX = -MOVE_SPEED;
        } else {
            ballVX *= FRICTION;
            if (fabsf(ballVX) < 0.1f) ballVX = 0;
        }

        ballVY += currentGravity;
        ballX  += ballVX;
        ballY  += ballVY;

        if (ballX - ballRadius < 0)     { ballX = ballRadius;         ballVX = 0; }
        if (ballX + ballRadius > WIDTH) { ballX = WIDTH - ballRadius; ballVX = 0; }

        ballAngle += ballVX * 2.0f;

        isGrounded = false;
        for (int i = 0; i < platformCount; i++) {
            Platform& p = platforms[i];
            if (!p.active) continue;
            float pL = p.x, pR = p.x + p.w;
            float pT = p.y + platformHeight, pB = p.y;
            bool xOverlap = (ballX + ballRadius*0.8f > pL) && (ballX - ballRadius*0.8f < pR);

            if (xOverlap && ballVY <= 0 &&
                ballY - ballRadius <= pT + fabsf(ballVY) + 1 &&
                ballY - ballRadius >= pB) {
                ballY      = pT + ballRadius;
                ballVY     = 0;
                isGrounded = true;
                ballY += currentScrollSpeed;
                if (p.foodPresent) {
                    score += 5;
                    p.foodPresent = false;
                    checkHi();
                }
                if (p.obstaclePresent) { gameOver = 1; playGameOverSound(); checkHi(); }
            }

            if (xOverlap && ballVY > 0 &&
                ballY + ballRadius >= pB - fabsf(ballVY) &&
                ballY + ballRadius <= pT) {
                ballVY = -ballVY * 0.3f;
            }

            bool yOverlap = (ballY + ballRadius > pB + 2) && (ballY - ballRadius < pT - 2);
            if (yOverlap) {
                if (ballX + ballRadius > pL && ballX < pL && ballVX > 0)
                    { ballX = pL - ballRadius; ballVX = -ballVX * 0.3f; }
                if (ballX - ballRadius < pR && ballX > pR && ballVX < 0)
                    { ballX = pR + ballRadius; ballVX = -ballVX * 0.3f; }
            }
        }

        if (ballY + ballRadius >= HEIGHT) {
            gameOver = 1; playGameOverSound(); checkHi();
        }
        if (ballY - ballRadius <= 0) {
            gameOver = 1; playGameOverSound(); checkHi();
        }
    }
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

void mymouse(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;
    int mx = x, my = HEIGHT - y;

    if (menuState == 1) {
        if      (my > HEIGHT-155 && my < HEIGHT-115) { resetGame(); menuState=2; playStartSound(); }  // New Game
        else if (my > HEIGHT-195 && my < HEIGHT-155) menuState=3;                                     // Level
        else if (my > HEIGHT-235 && my < HEIGHT-195) menuState=4;                                     // High Score
        else if (my > HEIGHT-275 && my < HEIGHT-235) { soundOn=!soundOn; if(!soundOn) stopSound(); }  // Sound
        else if (my > HEIGHT-315 && my < HEIGHT-275) menuState=5;                                     // About
        else if (my > HEIGHT-355 && my < HEIGHT-315) exit(0);                                         // Exit
    }
    else if (menuState == 2 && !gameOver) {
        if (mx > WIDTH-115 && mx < WIDTH-5 && my > HEIGHT-32 && my < HEIGHT-4) {
            isPaused = !isPaused;
            if (isPaused) stopSound();
            else          playStartSound();
        }
    }
}

void keyboard(unsigned char key, int x, int y) {
    if (menuState == 3) {
        if (key>='1'&&key<='5') { level=key-'0'; resetGame(); menuState=2; playStartSound(); }
        if (key=='b'||key=='B') menuState=1;
        return;
    }
    if (menuState==4) { if(key=='b'||key=='B') menuState=1; return; }
    if (menuState==5) { if(key=='b'||key=='B') menuState=1; return; }

    if (menuState==1) {
        if(key=='1') { resetGame(); menuState=2; playStartSound(); }  // New Game
        if(key=='2') menuState=3;                                      // Level      (was 3)
        if(key=='3') menuState=4;                                      // High Score (was 4)
        if(key=='4') { soundOn=!soundOn; if(!soundOn) stopSound(); }  // Sound      (was 5)
        if(key=='5') menuState=5;                                      // About      (was 6)
        if(key=='6') exit(0);                                          // Exit       (was 7)
        return;
    }

    if (menuState==2) {
        if((key=='p'||key=='P') && !gameOver) {
            isPaused = !isPaused;
            if (isPaused) stopSound();
            else          playStartSound();
        }
        if((key=='m'||key=='M') && gameOver) { menuState=1; gameOver=0; }
        if((key=='r'||key=='R') && gameOver) { resetGame(); menuState=2; playStartSound(); }
    }
}

void keyboardUp(unsigned char key, int x, int y) {}

void specialKeys(int key, int x, int y) {
    if (menuState!=2||gameOver||isPaused) return;
    if (key==GLUT_KEY_RIGHT) keyRight=true;
    if (key==GLUT_KEY_LEFT)  keyLeft=true;
    if (key==GLUT_KEY_UP && isGrounded) { ballVY = JUMP_FORCE; isGrounded = false; }
    if (key==GLUT_KEY_DOWN && !isGrounded) ballVY = -JUMP_FORCE * 0.9f;
}

void specialKeysUp(int key, int x, int y) {
    if (key==GLUT_KEY_RIGHT) keyRight=false;
    if (key==GLUT_KEY_LEFT)  keyLeft=false;
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WIDTH, HEIGHT);
    glutInitWindowPosition(100, 80);
    glutCreateWindow("ROLLING BALL");
    myInit();
    glutDisplayFunc(myDisplay);
    glutTimerFunc(16, update, 0);
    glutKeyboardFunc(keyboard);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialKeys);
    glutSpecialUpFunc(specialKeysUp);
    glutMouseFunc(mymouse);
    glutMainLoop();
    return 0;
}
