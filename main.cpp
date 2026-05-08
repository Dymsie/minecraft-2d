#include <SFML/Graphics.hpp>
#include <iostream>
#include <cmath>
#include <string>
#include <unordered_map>
#include <utility>


const int max_world_height = 100;

const int chunk_width = 16;
const int chunk_height = 16;

const int render_distance = 3;

const bool debug = true;

sf::Vector2f resolution = {1290, 720};

sf::Texture dirt("textures/dirt.png");
sf::Texture stone("textures/stone.png");
sf::Texture air("textures/air.png");
sf::Texture grass("textures/grass.png");

sf::Font font("ARIAL.TTF");
sf::Text text(font, "", 20);

enum EntityType {PLAYER, MOB, ITEM, PROJECTILE};
sf::RectangleShape chunk_border({0.f, 0.f});

class Entity{
    public:
        sf::Vector2f pos;
        sf::Vector2f v;

        float width, height;

        bool grounded;

        uint32_t id;

        bool alive;
        int hp;
        int max_health;

        EntityType type;
        
        Entity(sf::Vector2f pos, uint32_t id, EntityType type, int max_health = 20){
            this->pos = pos;
            this->v = {0.f, 0.f};
            this->width = 30;
            this->height = 200;
            this->grounded = 1;
            this->id = id;
            this->max_health = max_health;
            this->type = type;
        }

        void update(){
            this->pos += this->v;
        }
};

class Player : public Entity{
    public:
        Player(sf::Vector2f pos, uint32_t id, int max_health, EntityType type)
        : Entity(pos, id, type, max_health) {}
};


class Chunk{
    public:
        int x, y;

        int tab[chunk_width][chunk_height];

        Chunk(){
            this->x = 0;
            this->y = 0;
            cleanChunk();        
        };
    
    void generateChunk(){
        int world_y = 0, local_x = 0, local_y = 0;


        for(int y = 0; y < chunk_height; y++){
            local_y = this->y + y;
            for(int x = 0; x < chunk_width; x++){
                local_x = this->x + x;
                world_y = 30 + sin(local_x * 0.2) * 10;

        

                if(local_y > world_y){
                    tab[x][y] = 1;
                } else if(local_y == world_y){
                    tab[x][y] = 2;
                } else{
                    tab[x][y] = 0;
                }
            }
        }

    }

    void setOriginPos(int x, int y){
        this->x = x;
        this->y = y;
    }

    sf::Vector2f getOriginPos(){
        return {(float)this->x, (float)this->y};
    }
   
    void cleanChunk(){
        for(int x = 0; x < chunk_width; x++){
            for(int y = 0; y < chunk_height; y++){
                this->tab[x][y] = 0;
            }
        }
    }
};

std::unordered_map<std::string, Chunk> chunks;

void drawTerrain(sf::RenderWindow& window, sf::RectangleShape& block);
void renderChunks(sf::RenderWindow& window, sf::View& view, sf::RectangleShape& block, std::unordered_map<std::string, Chunk>& chunks);
void drawChunk(sf::RenderWindow& window, sf::RectangleShape& block, Chunk& chunk);
void debugInfo(sf::RenderWindow& window, sf::View& view);

int main(){

    srand(time(0));

    sf::RenderWindow window(sf::VideoMode({1290, 720}), "Moczopedny Wtorek");

    sf::View view(sf::FloatRect({0.f, 0.f}, resolution));
    sf::View view_debug(sf::FloatRect({0.f, 0.f}, resolution));

    // x shape
    sf::RectangleShape block({30.f, 30.f});
    view.zoom(1);
    view.setCenter({0.f, 0.f});
    chunk_border.setFillColor(sf::Color::Transparent);
    chunk_border.setOutlineColor(sf::Color::Red);
    chunk_border.setOutlineThickness(1);

    window.setFramerateLimit(60);

    //player
    sf::RectangleShape player_sprite({30.f, 200.f});
    Player player({0.f, 0.f}, 1, 20, PLAYER);

    while(window.isOpen()){
        while(auto event = window.pollEvent()){
            if(event->is<sf::Event::Closed>()){
                window.close();
            }
            if(auto* key = event->getIf<sf::Event::KeyPressed>()){
                if(key->scancode == sf::Keyboard::Scancode::Enter){

                } 
                if(key->scancode == sf::Keyboard::Scancode::A){
                    view.move({-5.f, 0.f});
                } 
                if(key->scancode == sf::Keyboard::Scancode::D){
                    view.move({5.f, 0.f});
                } 
                if(key->scancode == sf::Keyboard::Scancode::W){
                    view.move({0.f, -5.f});
                } 
                if(key->scancode == sf::Keyboard::Scancode::S){
                    view.move({0.f, 5.f});
                } 
                if(key->scancode == sf::Keyboard::Scancode::Down){
                    view.zoom(1.1);
                } 
                if(key->scancode == sf::Keyboard::Scancode::Up){
                    view.zoom(0.9);
                } 
            }

        }
        

        window.clear();
        window.setView(view);
        renderChunks(window, view, block, chunks);
       
        window.setView(view_debug);
        debugInfo(window, view);
        window.display();


    }
    return 0;
}

void renderChunks(sf::RenderWindow& window, sf::View& camera, sf::RectangleShape& block, std::unordered_map<std::string, Chunk>& chunks){
    int start = render_distance * -1;
    int stop = render_distance-1;
    std::string key;

    sf::Vector2f camera_pos = camera.getCenter();
    sf::Vector2f multi = {floor(camera_pos.x/30 / 16),floor(camera_pos.y/30 / 16)};
    
    for(int x = start; x <= stop; x++){ 
        for(int y = start; y <= stop; y++){
            key = std::to_string((multi.x-x)) + "," + std::to_string((multi.y-y));
            if(chunks.find(key) == chunks.end()){
                chunks[key] = Chunk();
                chunks[key].setOriginPos(16*(multi.x-x), 16*(multi.y-y));
                chunks[key].generateChunk();
            } 

        }
    }

    for(auto it = chunks.begin(); it != chunks.end();){
        if(sqrt(pow(camera_pos.x/30 - it->second.getOriginPos().x, 2) + pow(camera_pos.y/30 - it->second.getOriginPos().y, 2))  > stop*16){
            it = chunks.erase(it);
        }else{
            it++;
        }

    }

    for(std::pair<std::string, Chunk> i : chunks){
        drawChunk(window, block, i.second);
    }
    

   //
}

void drawChunk(sf::RenderWindow& window, sf::RectangleShape& block, Chunk& chunk){
    
    // chunk data -> blocks
    sf::Vector2f pos = {(float)chunk.x * 30, (float)chunk.y * 30};
    pos = {floor(pos.x), floor(pos.y)};
    chunk_border.setPosition(pos);

    for(int y = 0; y < chunk_height; y++){
        for(int x = 0; x < chunk_width; x++){
            block.setPosition({pos.x, pos.y});
            if(chunk.tab[x][y] == 1){
                block.setTexture(&dirt);
            }else if(chunk.tab[x][y] == 2){
                block.setTexture(&grass);
            }else{
                block.setTexture(&air);
            }
            window.draw(block);

            if(debug){
                text.setCharacterSize(5);
                text.setString(std::to_string(x) + ", " + std::to_string(y));
                text.setPosition({pos.x, pos.y});
                window.draw(text);
                

            }

            pos.x += 30;
            //sf::sleep(sf::milliseconds(3));
            //window.display();
        }
        pos.y += 30;
        pos.x = chunk.x * 30;
    }
    text.setCharacterSize(20);
    text.setString(std::to_string(chunk.getOriginPos().x) + ", " + std::to_string(chunk.getOriginPos().y));
    text.setPosition({(float)chunk.x * 30 + 10, (float)chunk.y * 30 + 10});
    window.draw(text);
    chunk_border.setSize({(30.f * 16.f)-1, (30.f * 16.f) - 1});
    window.draw(chunk_border);
}

void debugInfo(sf::RenderWindow& window, sf::View& view){

    sf::Vector2f view_pos = view.getCenter();
    text.setString("cam px: " + std::to_string((int)(view_pos.x)) + ", " + std::to_string(view_pos.y));
    text.setPosition({0.f, 0.f});
    window.draw(text);
    text.setString("cam cords: " + std::to_string((int)(view_pos.x/30)) + ", " + std::to_string(view_pos.y/30));
    text.setPosition({0.f, 50.f});
    window.draw(text);

}

