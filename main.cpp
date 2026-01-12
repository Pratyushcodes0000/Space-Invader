#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <vector>
#include <cstdlib>
#include <iostream>

//constants
const int FRAME_W = 173;
const int FRAME_H = 291;
const int BULLET_W = 68;
int BULLET_H = 285/3;
const int SCALE = 2;
const int WINDOW_W = 800;
const int WINDOW_H = 600;
const int MAX_STARS = 100;
const int MAX_METEORS = 5;
const float FRAME_DELAY = 0.12f;
float meteorSpawnTimer = 0.0f;
float meteorSpwanDelay = 0.5f;

struct Star{
    float x,y;
    float speed;
};

std::vector<Star> stars;

void initStars(int count){
    stars.clear();
    for (int i = 0; i < count; i++)
    {
        Star s;
        s.x = rand() % WINDOW_W;
        s.y = rand() % WINDOW_H;
        s.speed = 100 + rand() % 300;
        stars.push_back(s);
    }
    
}
void updateStars(float dt){
    for (auto& s : stars){
        s.y += s.speed * dt;
        
        if(s.y > WINDOW_H){
            s.y = 0;
            s.x = rand()% WINDOW_W;
        }
    }
    
}
void renderStars(SDL_Renderer* renderer){
SDL_SetRenderDrawColor(renderer,255,255,255,255);
for(auto& s : stars){
    SDL_Rect r = {
        (int)s.x,
        (int)s.y,
        2,2
    };
    SDL_RenderFillRect(renderer,&r);
}
}

struct SpaceShip {
 float x,y;
 float vy;
 float speed;
 bool isShooting;
};
SpaceShip spaceship = {(WINDOW_W - FRAME_W/SCALE)/SCALE,450,0.0f,500.0f,false};

struct Bullet{
    float x,y;
    float vy;
    float speed;
};

Bullet bullet = {0,0,0.0f,1000.0f};

struct Animation{
    int currentFrame;
    float frameTime;
};

Animation spaceship_animation = {0,0.0f};
Animation bullet_animation = {0,0.0f};

enum MeteorState{
 METEOR,
 METEOR_EXPLOSION
};

struct Meteor{
    float x,y;
    float vy;
    float speed;
    bool active;
    uint8_t hitcount;
    MeteorState meteorState; 
    int explosionFrame;
    float explosionTimer;
};
std::vector<Meteor> meteors;

void initMeteors(uint16_t count){
    meteors.clear();
    for (uint16_t i = 0; i < count; i++)
    {
      meteors.push_back({0,0,0,0.0f,false,0,METEOR,1,0.0f});
    }
    
}

void spawn_meteor(){
    for(auto& m : meteors){
        if (!m.active){
            m.active = true;
            m.x = rand() % WINDOW_W;
            m.y = -50;
            m.speed = 150 + rand() % 200;
            return;
        }
    }
}
void updateMeteors(float dt){
    meteorSpawnTimer += dt;

    if (meteorSpawnTimer >= meteorSpwanDelay)
    {
        spawn_meteor();
        meteorSpawnTimer = 0.0f;
    }

    for (auto& m : meteors)
    {
        if (!m.active) continue;

       if(m.meteorState == METEOR){
         m.y += m.speed * dt;

         if (m.y > WINDOW_H)
        {
            m.active = false; // recycle
        }
       }
       else if(m.meteorState == METEOR_EXPLOSION){
        m.explosionTimer += dt;

        if (m.explosionTimer >= FRAME_DELAY){
            m.explosionFrame++;
            m.explosionTimer = 0.0f; 
        }
        if (m.explosionFrame >=7){
            m.active = false;
            m.meteorState = METEOR;
            m.hitcount = 0;
        }
       } 
    }
}

void renderMeteor(SDL_Renderer* renderer,SDL_Texture* tex,SDL_Texture* explosiontex){
    int w, h;
    SDL_QueryTexture(tex, nullptr, nullptr, &w, &h);

    for (auto& m : meteors)
    {
        if(!m.active){
            continue;
        }
        SDL_Rect dst = {
            (int)m.x,
            (int)m.y,
            w ,
            h 
        };
        if (m.meteorState == METEOR)
        {
            SDL_RenderCopy(renderer,tex,nullptr,&dst);
        }
        else if(m.meteorState == METEOR_EXPLOSION){
            SDL_Rect src = {
                m.explosionFrame * w,
                0,
                w,
                h
            };
            SDL_RenderCopy(renderer,explosiontex,&src,&dst);
        }
    }
}

bool check_collision(const SDL_Rect& a ,const SDL_Rect& b ){
    return(
        a.x < b.x + b.w &&
        a.x + a.w > b.x &&
        a.y < b.y + b.h &&
        a.y + a.h > b.y
    );
}

//check collision between bullet and meteor
void check_collision_bullet_meteor(SDL_Texture* meteorTex){
    
    if (!spaceship.isShooting){
        return;
    }
    SDL_Rect bulletRect = {
        (int)bullet.x,
        (int)bullet.y,
        BULLET_W / SCALE, 
        BULLET_H / SCALE
    };

    int mw,mh;
    SDL_QueryTexture(meteorTex,nullptr,nullptr,&mw,&mh);

    for (auto& m : meteors){
        if (!m.active){
            continue;
        }

        SDL_Rect meteorRect = {
            (int)m.x,
            (int)m.y,
            mw / SCALE,
            mh / SCALE
        };

        if (check_collision(bulletRect,meteorRect)){
           spaceship.isShooting = false;
           m.hitcount++;
           if (m.hitcount >= 1 && m.meteorState == METEOR){
            m.meteorState = METEOR_EXPLOSION;
            m.explosionFrame = 0;
            m.explosionTimer = 0.0f;   
           }
           break;
        }  
    }
}

//check collision between meteor and spaceship
// void check_collision_spaceship_meteor(){
//     if (SDL_HasIntersection()){
        
//     }
    
// }

void handleInput(SDL_Renderer* renderer , float dt){
 const Uint8* keys = SDL_GetKeyboardState(NULL);
  if (keys[SDL_SCANCODE_A]){
     spaceship.x -= spaceship.speed * dt;
  }
  if (keys[SDL_SCANCODE_D]){
    spaceship.x += spaceship.speed * dt;
  }
  if(keys[SDL_SCANCODE_P] && !spaceship.isShooting){
    spaceship.isShooting = true;
    bullet.x = spaceship.x + (FRAME_W / SCALE) / 2 - BULLET_W / 2;
    bullet.y = spaceship.y;
    bullet.vy = -bullet.speed;
  }
}

void clamp(){
    if (spaceship.x < 0){
      spaceship.x = 0;
    }
    if (spaceship.x + FRAME_W/SCALE > WINDOW_W){
      spaceship.x = WINDOW_W - FRAME_W/SCALE ; 
    }
}


void render_spaceship(SDL_Renderer* renderer , SDL_Texture* tex , const SpaceShip& s ,const Animation& anim){
      SDL_Rect src = {
        spaceship_animation.currentFrame * FRAME_W,
        0,
        FRAME_W,
        FRAME_H 
    };
      SDL_Rect dst = {
            (int)spaceship.x,
            (int)spaceship.y,
            FRAME_W / SCALE,
            FRAME_H / SCALE,
    };
        SDL_RenderCopy(renderer, tex,&src,&dst);
}

void render_bullet(SDL_Renderer* renderer,SDL_Texture* tex , const Bullet& b,const Animation& anim){
SDL_Rect src = {
    bullet_animation.currentFrame * BULLET_W,
    0,
    BULLET_W,
    BULLET_H
};
SDL_Rect dst = {
    (int)bullet.x,
    (int)bullet.y,
    BULLET_W,
    BULLET_H
};
SDL_RenderCopy(renderer,tex,&src,&dst);
}

void bullet_trace(float dt){
  if (!spaceship.isShooting) return;
    
  //bullet upward movement
    bullet.y += bullet.vy * dt;

    //reset bullet
    if (bullet.y + BULLET_H < 0)
        spaceship.isShooting = false;
}

// void updateAnimation(Animation& anim , float dt , int frames){
//  anim.frameTime += dt;
//  if (anim.frameTime >= FRAME_DELAY){
//     anim.currentFrame = (anim.currentFrame + 1) % frames;
//     anim.frameTime = 0.0f;
//  }
// }

int main(){
    SDL_Init(SDL_INIT_VIDEO);
    IMG_Init(IMG_INIT_PNG);

    SDL_Window* window = SDL_CreateWindow(
        "Space Shooter",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WINDOW_W,
        WINDOW_H,
        0
    );

    initStars(MAX_STARS);
    initMeteors(MAX_METEORS);

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window,-1,SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY , "0");

    //load textures
    SDL_Texture* SpaceshipTex = IMG_LoadTexture(renderer , "assets/spaceship.png");
    SDL_Texture* BulletTex = IMG_LoadTexture(renderer , "assets/bullet.png");
    SDL_Texture* MeteorTex = IMG_LoadTexture(renderer,"assets/Asteroid.png");
    SDL_Texture* MeteorExplosionTex = IMG_LoadTexture(renderer, "assets/Asteroid-Sprite.png");

    if (!SpaceshipTex || !BulletTex || !MeteorTex || !MeteorExplosionTex){
        std::cout << IMG_GetError() << std::endl;
        return 1;
    }

    Uint32 lastTick = SDL_GetTicks();
    bool running = true;

    while (running){
        SDL_Event e;
         while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT)
                running = false;
        }
        Uint32 now = SDL_GetTicks();
        float dt = (now - lastTick) / 1000.0f;
        lastTick = now;

         handleInput(renderer , dt);
         bullet_trace(dt);
         clamp();
         updateStars(dt);
         updateMeteors(dt);
        //  updateAnimation();
         check_collision_bullet_meteor(MeteorTex);
        //render
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        renderStars(renderer);
        renderMeteor(renderer,MeteorTex,MeteorExplosionTex);
        if(spaceship.isShooting) render_bullet(renderer,BulletTex,bullet,bullet_animation);
        render_spaceship(renderer,SpaceshipTex,spaceship,spaceship_animation);
        SDL_RenderPresent(renderer);
    }
 SDL_DestroyTexture(SpaceshipTex);
 SDL_DestroyTexture(BulletTex);
 SDL_DestroyTexture(MeteorTex);
 SDL_DestroyTexture(MeteorExplosionTex);
 SDL_DestroyRenderer(renderer);
 SDL_DestroyWindow(window);
 IMG_Quit();
 SDL_Quit();
 return 0;   
}
