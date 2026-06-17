#include <SFML/Graphics.hpp>
#include <vector>
#include <stack>
#include <queue>
#include <algorithm>
#include <cstdlib>
#include <string>
#include <cmath>

const int COLS = 60, ROWS = 40;
const int CELL = 18;
const int WIDTH  = COLS * CELL;
const int HEIGHT = ROWS * CELL + 50;

struct Cell {
    bool walls[4] = {true,true,true,true}; // N E S W
    bool visited = false;
};

Cell grid[ROWS][COLS];

int dx[] = {0,1,0,-1};
int dy[] = {-1,0,1,0};
int opp[] = {2,3,0,1};

bool inBounds(int x,int y){ return x>=0&&x<COLS&&y>=0&&y<ROWS; }

// --- Generation state ---
struct GenState {
    std::stack<std::pair<int,int>> stk;
    bool done = false;
    int cx=0, cy=0;
};
GenState gen;

void initGen(){
    for(int r=0;r<ROWS;r++)
        for(int c=0;c<COLS;c++)
            grid[r][c]={};
    gen.done=false;
    gen.cx=0; gen.cy=0;
    while(!gen.stk.empty()) gen.stk.pop();
    grid[0][0].visited=true;
    gen.stk.push({0,0});
}

bool genStep(){
    if(gen.stk.empty()){gen.done=true;return false;}
    auto [x,y]=gen.stk.top();
    gen.cx=x; gen.cy=y;

    std::vector<int> dirs={0,1,2,3};
    std::vector<int> nbrs;
    for(int d:dirs){
        int nx=x+dx[d], ny=y+dy[d];
        if(inBounds(nx,ny)&&!grid[ny][nx].visited) nbrs.push_back(d);
    }
    if(nbrs.empty()){gen.stk.pop();return true;}

    int d=nbrs[rand()%nbrs.size()];
    int nx=x+dx[d], ny=y+dy[d];
    grid[y][x].walls[d]=false;
    grid[ny][nx].walls[opp[d]]=false;
    grid[ny][nx].visited=true;
    gen.stk.push({nx,ny});
    return true;
}

// --- Solve state (A*) ---
struct Node {
    int x,y,g;
    float f;
    bool operator>(const Node& o)const{return f>o.f;}
};

std::vector<std::pair<int,int>> solvePath;
std::vector<std::vector<int>> cameFromX, cameFromY;
std::vector<std::pair<int,int>> openVis; // for visualization
bool solveRunning=false, solveDone=false;

struct AStarState {
    std::priority_queue<Node,std::vector<Node>,std::greater<Node>> pq;
    std::vector<std::vector<int>> gCost;
    std::vector<std::vector<bool>> closed;
    bool running=false;
};
AStarState astar;

float heur(int x,int y){
    return std::abs(x-(COLS-1))+std::abs(y-(ROWS-1));
}

void initSolve(){
    solvePath.clear();
    openVis.clear();
    solveDone=false;
    solveRunning=true;
    cameFromX.assign(ROWS,std::vector<int>(COLS,-1));
    cameFromY.assign(ROWS,std::vector<int>(COLS,-1));
    astar.gCost.assign(ROWS,std::vector<int>(COLS,999999));
    astar.closed.assign(ROWS,std::vector<bool>(COLS,false));
    while(!astar.pq.empty()) astar.pq.pop();
    astar.gCost[0][0]=0;
    astar.pq.push({0,0,0,heur(0,0)});
    astar.running=true;
}

bool solveStep(){
    if(!astar.running||astar.pq.empty()){solveRunning=false;solveDone=true;return false;}
    auto [x,y,g,f]=astar.pq.top(); astar.pq.pop();
    if(astar.closed[y][x]) return true;
    astar.closed[y][x]=true;
    openVis.push_back({x,y});

    if(x==COLS-1&&y==ROWS-1){
        // reconstruct path
        int cx=COLS-1,cy=ROWS-1;
        while(!(cx==0&&cy==0)){
            solvePath.push_back({cx,cy});
            int px=cameFromX[cy][cx], py=cameFromY[cy][cx];
            cx=px; cy=py;
        }
        solvePath.push_back({0,0});
        std::reverse(solvePath.begin(),solvePath.end());
        solveRunning=false; solveDone=true;
        return false;
    }

    for(int d=0;d<4;d++){
        if(grid[y][x].walls[d]) continue;
        int nx=x+dx[d],ny=y+dy[d];
        if(!inBounds(nx,ny)||astar.closed[ny][nx]) continue;
        int ng=g+1;
        if(ng<astar.gCost[ny][nx]){
            astar.gCost[ny][nx]=ng;
            cameFromX[ny][nx]=x;
            cameFromY[ny][nx]=y;
            astar.pq.push({nx,ny,ng,(float)ng+heur(nx,ny)});
        }
    }
    return true;
}

int main(){
    sf::RenderWindow window(sf::VideoMode({(unsigned)WIDTH,(unsigned)HEIGHT}),
        "Maze | Space: Generate | Enter: Solve | F: Fast | R: Reset");
    window.setFramerateLimit(60);
    srand(42);

    enum State { IDLE, GENERATING, GEN_DONE, SOLVING, SOLVED } state = IDLE;

    int stepsPerFrame = 4;
    bool fast = false;

    sf::Font font;
    bool hasFont = font.openFromFile("C:/Windows/Fonts/arial.ttf");
    sf::Text hud(font);
    hud.setCharacterSize(15);
    hud.setFillColor(sf::Color::White);
    hud.setOutlineColor(sf::Color::Black);
    hud.setOutlineThickness(1.5f);
    hud.setPosition({8.f, (float)HEIGHT - 40.f});

    sf::RectangleShape cellShape((sf::Vector2f){(float)CELL,(float)CELL});

    initGen();
    state = GENERATING;

    while(window.isOpen()){
        while(auto ev = window.pollEvent()){
            if(ev->is<sf::Event::Closed>()) window.close();
            if(auto* k = ev->getIf<sf::Event::KeyPressed>()){
                if(k->code == sf::Keyboard::Key::Escape) window.close();
                if(k->code == sf::Keyboard::Key::Space){
                    initGen(); state=GENERATING;
                }
                if(k->code == sf::Keyboard::Key::Enter && state==GEN_DONE){
                    initSolve(); state=SOLVING;
                }
                if(k->code == sf::Keyboard::Key::F) fast=!fast;
                if(k->code == sf::Keyboard::Key::R){
                    initGen(); state=GENERATING;
                }
            }
        }

        int spf = fast ? 120 : stepsPerFrame;

        if(state==GENERATING){
            for(int i=0;i<spf;i++) if(!genStep()){state=GEN_DONE;break;}
        }
        if(state==SOLVING){
            for(int i=0;i<spf*2;i++) if(!solveStep()){state=SOLVED;break;}
        }

        window.clear(sf::Color(18,20,30));

        // Draw cells background
        for(int r=0;r<ROWS;r++){
            for(int c=0;c<COLS;c++){
                float px=c*CELL, py=r*CELL;

                // Cell fill color
                sf::Color fill(28,32,48);
                if(state==SOLVING||state==SOLVED){
                    // visited by A* = teal
                    if(astar.closed.size()>0 && astar.closed[r][c])
                        fill=sf::Color(30,80,90);
                }
                cellShape.setPosition({px,py});
                cellShape.setFillColor(fill);
                window.draw(cellShape);
            }
        }

        // Draw solve path
        if((state==SOLVING||state==SOLVED)&&!solvePath.empty()){
            float t=0.f;
            for(auto& [x,y]:solvePath){
                float ratio=t/solvePath.size();
                sf::Color pc(
                    (uint8_t)(50+ratio*205),
                    (uint8_t)(220-ratio*120),
                    (uint8_t)(100+ratio*80));
                cellShape.setPosition({(float)x*CELL,(float)y*CELL});
                cellShape.setFillColor(pc);
                window.draw(cellShape);
                t+=1.f;
            }
        }

        // Current gen cell highlight
        if(state==GENERATING){
            cellShape.setPosition({(float)gen.cx*CELL,(float)gen.cy*CELL});
            cellShape.setFillColor(sf::Color(255,200,50,200));
            window.draw(cellShape);
        }

        // Start / End markers
        cellShape.setPosition({0.f,0.f});
        cellShape.setFillColor(sf::Color(50,220,100));
        window.draw(cellShape);
        cellShape.setPosition({(float)(COLS-1)*CELL,(float)(ROWS-1)*CELL});
        cellShape.setFillColor(sf::Color(220,80,80));
        window.draw(cellShape);

        // Draw walls
        sf::VertexArray walls(sf::PrimitiveType::Lines);
        sf::Color wc(200,210,230);
        for(int r=0;r<ROWS;r++){
            for(int c=0;c<COLS;c++){
                float px=c*CELL, py=r*CELL;
                // N
                if(grid[r][c].walls[0]){
                    walls.append(sf::Vertex{sf::Vector2f(px,py),wc});
                    walls.append(sf::Vertex{sf::Vector2f(px+CELL,py),wc});
                }
                // E
                if(grid[r][c].walls[1]){
                    walls.append(sf::Vertex{sf::Vector2f(px+CELL,py),wc});
                    walls.append(sf::Vertex{sf::Vector2f(px+CELL,py+CELL),wc});
                }
                // S
                if(grid[r][c].walls[2]){
                    walls.append(sf::Vertex{sf::Vector2f(px,py+CELL),wc});
                    walls.append(sf::Vertex{sf::Vector2f(px+CELL,py+CELL),wc});
                }
                // W
                if(grid[r][c].walls[3]){
                    walls.append(sf::Vertex{sf::Vector2f(px,py),wc});
                    walls.append(sf::Vertex{sf::Vector2f(px,py+CELL),wc});
                }
            }
        }
        window.draw(walls);

        if(hasFont){
            std::string msg;
            if(state==GENERATING) msg="Generating maze... (F: Fast)";
            else if(state==GEN_DONE) msg="Maze ready! Press ENTER to solve with A* | Space: Regenerate";
            else if(state==SOLVING) msg="Solving with A*... (F: Fast)";
            else if(state==SOLVED) msg="Solved! Path length: "+std::to_string(solvePath.size())+" | Space: New Maze";
            hud.setString(msg);
            window.draw(hud);
        }

        window.display();
    }
    return 0;
}
