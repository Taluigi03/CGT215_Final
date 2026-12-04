#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

const float W = 800, H = 600;
struct Rect {
    float x, y, w, h;
    int kind = 0;
    bool hits(const Rect& b) const {
        return x < b.x+b.w && x+w > b.x && y < b.y+b.h && y+h > b.y;
    }
};
struct Bullet { Rect box; float speed; bool enemy; };
struct Game {
    Rect player{380,550,40,18};
    std::vector<Rect> aliens, shields;
    std::vector<Bullet> bullets;
    Rect power{0,0,18,18};
    bool powerOn = false, powerDropped = false;
    int score = 0, lives = 3, direction = 1, shooter = 0;
    float fireTimer = 0, enemyTimer = 1, rapid = 0, invincible = 0;
    bool over = false, won = false;
    Game() {
        for(int row=0; row<5; row++)
            for(int col=0; col<11; col++)
                aliens.push_back({90.f+col*47,65.f+row*35,30,20,row==0?0:row<3?1:2});
        for(int bunker=0; bunker<4; bunker++)
            for(int row=0; row<4; row++)
                for(int col=0; col<9; col++) {
                    if(row>=2 && col>=3 && col<=5) continue;
                    shields.push_back({83.f+bunker*185+col*9,460.f+row*9,9,9});
                }
    }
    void update(float dt, bool left, bool right, bool shoot) {
        if(over || won) return;
        player.x = std::max(0.f,std::min(W-player.w,player.x+((right?1:0)-(left?1:0))*300*dt));
        rapid = std::max(0.f,rapid-dt);
        invincible = std::max(0.f,invincible-dt);
        fireTimer -= dt;
        if(shoot && fireTimer<=0) {
            bullets.push_back({{player.x+18,player.y-12,4,12},-420,false});
            fireTimer = rapid>0 ? .09f : .40f;
        }
        float dx = direction*(35.f+(55-aliens.size())*1.5f)*dt;
        bool edge=false;
        for(const auto& a:aliens) if(a.x+dx<15 || a.x+a.w+dx>W-15) edge=true;
        if(edge) { direction=-direction; for(auto& a:aliens) a.y+=15; }
        else for(auto& a:aliens) a.x+=dx;
        for(const auto& a:aliens) if(a.y+a.h>=player.y) over=true;
        // Aliens also chew through bunkers as they descend.
        shields.erase(std::remove_if(shields.begin(),shields.end(),[&](const Rect& s){
            for(const auto& a:aliens) if(a.hits(s)) return true;
            return false;
        }),shields.end());
        enemyTimer-=dt;
        if(enemyTimer<=0 && !aliens.empty()) {
            Rect a=aliens[shooter++ % aliens.size()];
            for(const auto& b:aliens) if(std::abs(b.x-a.x)<2 && b.y>a.y) a=b;
            bullets.push_back({{a.x+13,a.y+a.h,4,10},220,true});
            enemyTimer=.85f;
        }
        for(size_t i=0; i<bullets.size();) {
            auto& b=bullets[i]; b.box.y+=b.speed*dt;
            bool remove=b.box.y+b.box.h<0 || b.box.y>H;
            for(size_t j=0; !remove && j<shields.size();j++) if(b.box.hits(shields[j])) {
                shields.erase(shields.begin()+j); remove=true; break;
            }
            if(!remove && !b.enemy) {
                for(size_t j=0;j<aliens.size();j++) if(b.box.hits(aliens[j])) {
                    Rect a=aliens[j]; aliens.erase(aliens.begin()+j); score+=10; remove=true;
                    if(score>=100 && !powerDropped) {
                        power={a.x+6,a.y,18,18}; powerOn=true; powerDropped=true;
                    }
                    break;
                }
            } else if(!remove && b.enemy && b.box.hits(player)) {
                remove=true;
                if(invincible<=0) { --lives; invincible=1.2f; if(lives<=0) over=true; }
            }
            if(remove) bullets.erase(bullets.begin()+i); else ++i;
        }
        if(powerOn) {
            power.y+=115*dt;
            if(power.hits(player)) { rapid=5; powerOn=false; fireTimer=0; }
            else if(power.y>H) powerOn=false;
        }
        if(aliens.empty() && !over) won=true;
    }
};

#ifdef LOGIC_TEST
#include <cassert>
int main() {
    Game g; assert(g.aliens.size()==55 && g.lives==3);
    g.update(.01f,true,false,false); assert(g.player.x<380);
    g.update(.01f,false,false,true); assert(!g.bullets.empty());
    g.bullets.clear(); g.score=90;
    auto a=g.aliens.front(); g.bullets.push_back({a,0,false});
    g.update(.01f,false,false,false); assert(g.score==100 && g.powerOn);
    g.power=g.player; g.update(.01f,false,false,false); assert(g.rapid==5 && !g.powerOn);
    g.bullets.clear(); g.update(.01f,false,false,true); assert(g.fireTimer<.1f);
    g.bullets.clear(); g.bullets.push_back({g.shields.front(),0,true});
    auto n=g.shields.size(); g.update(.01f,false,false,false); assert(g.shields.size()==n-1);
    g.bullets.push_back({g.player,0,true}); g.update(.01f,false,false,false); assert(g.lives==2);
    g.aliens.clear(); g.update(.01f,false,false,false); assert(g.won);
    std::cout << "Logic tests passed\n";
}
#else
#include <SFML/Graphics.hpp>
#include <string>
void drawBox(sf::RenderWindow& window, const Rect& r, sf::Color color) {
    sf::RectangleShape shape(sf::Vector2f(r.w,r.h));
    shape.setPosition(r.x,r.y); shape.setFillColor(color); window.draw(shape);
}
bool drawSprite(sf::RenderWindow& window, const sf::Texture& texture, const Rect& r, sf::Color tint=sf::Color::White) {
    if(texture.getSize().x==0) return false;
    sf::Sprite sprite(texture);
    sprite.setPosition(r.x,r.y);
    sprite.setScale(r.w/texture.getSize().x,r.h/texture.getSize().y);
    sprite.setColor(tint); window.draw(sprite); return true;
}
int main() {
    sf::RenderWindow window(sf::VideoMode(800,600),"Space Invaders Beta");
    window.setFramerateLimit(60);
    Game game; sf::Clock clock, animation;
    sf::Texture ship, power, laser, enemyLaser, alien[3][2];
    ship.loadFromFile("assets/ship.png");
    power.loadFromFile("assets/power.png");
    laser.loadFromFile("assets/laser.png");
    enemyLaser.loadFromFile("assets/enemy_laser.png");
    const char* names[]={"squid","crab","octopus"};
    for(int i=0;i<3;i++) for(int j=0;j<2;j++)
        alien[i][j].loadFromFile(std::string("assets/")+names[i]+(j?"2.png":".png"));
    while(window.isOpen()) {
        sf::Event event;
        while(window.pollEvent(event)) {
            if(event.type==sf::Event::Closed) window.close();
            if(event.type==sf::Event::KeyPressed) {
                if(event.key.code==sf::Keyboard::Escape) window.close();
                if(event.key.code==sf::Keyboard::R) game=Game();
            }
        }
        float dt=std::min(clock.restart().asSeconds(),.033f);
        bool left=sf::Keyboard::isKeyPressed(sf::Keyboard::Left)||sf::Keyboard::isKeyPressed(sf::Keyboard::A);
        bool right=sf::Keyboard::isKeyPressed(sf::Keyboard::Right)||sf::Keyboard::isKeyPressed(sf::Keyboard::D);
        game.update(dt,left,right,sf::Keyboard::isKeyPressed(sf::Keyboard::Space));
        std::string title="Space Invaders Beta | Score: "+std::to_string(game.score)+" | Lives: "+std::to_string(game.lives);
        if(game.rapid>0) title+=" | RAPID FIRE: "+std::to_string((int)std::ceil(game.rapid))+"s";
        if(game.won) title+=" | YOU WIN - R to restart";
        else if(game.over) title+=" | GAME OVER - R to restart";
        window.setTitle(title);
        window.clear(sf::Color(15,15,20));
        for(const auto& a:game.aliens) {
            if(!drawSprite(window,alien[a.kind][int(animation.getElapsedTime().asSeconds()*2)%2],a))
                drawBox(window,a,sf::Color(210,210,210));
        }
        for(const auto& s:game.shields) drawBox(window,s,sf::Color(30,155,70));
        for(const auto& b:game.bullets) if(!drawSprite(window,b.enemy?enemyLaser:laser,b.box)) drawBox(window,b.box,b.enemy?sf::Color::Red:sf::Color::White);
        if(game.powerOn && !drawSprite(window,power,game.power)) drawBox(window,game.power,sf::Color::Yellow);
        if(game.invincible<=0 || (int)(game.invincible*12)%2==0) {
            sf::Color c=game.rapid>0?sf::Color::Yellow:sf::Color::Green;
            if(!drawSprite(window,ship,game.player,game.rapid>0?sf::Color(255,255,0):sf::Color::White)) drawBox(window,game.player,c);
        }
        for(int i=0;i<game.lives;i++) drawBox(window,{15.f+i*24,15,18,8},sf::Color::Green);
        if(game.rapid>0) drawBox(window,{W-215,15,200*game.rapid/5,8},sf::Color::Yellow);
        window.display();
    }
}
#endif
