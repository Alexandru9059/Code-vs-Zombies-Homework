#include <bits/stdc++.h>

using namespace std;

typedef long long LL;
constexpr LL INF = 1LL * 1e18;
constexpr int SIMULATION_ITERATIONS = 300; 

mt19937 rnd(543721423);

int Generate (int left, int right) {
    return left + rnd() % (right - left);
}

LL fib[50];
void initFib() {
    fib[1] = 1; 
    fib[2] = 2;
    for(int i = 3; i < 40; ++ i) 
        fib[i] = fib[i-1] + fib[i-2];
}

class Entity {
private:
    int id;
    int x, y;
public:
    Entity () : x(0), y(0), id(0) {}
    Entity (int X, int Y, int I) : x(X), y(Y), id(I) {}

    int getx () const { return x; }
    int gety () const { return y; }
    int getid() const { return id; }

    void movex (double val) { x = floor(double(x) + val); }
    void movey (double val) { y = floor(double(y) + val); }
};

long long DistSq (const Entity& A, const Entity& B) {
    return 1LL * (A.getx() - B.getx()) * (A.getx() - B.getx()) + 
           1LL * (A.gety() - B.gety()) * (A.gety() - B.gety());
}

struct GameState {
    vector <Entity> humans;
    vector <Entity> zombies;
    Entity Ash;
    LL score;
    bool gameOver;

    GameState() : score(0), gameOver(false) {}

    void readInput() {
        int x, y;
        cin >> x >> y; cin.ignore();
        Ash = Entity(x, y, 0);

        int human_count;
        cin >> human_count; cin.ignore();
        humans.clear();
        for (int i = 0; i < human_count; i++) {
            int id, hx, hy;
            cin >> id >> hx >> hy; cin.ignore();
            humans.emplace_back(hx, hy, id);
        }
        
        int zombie_count;
        cin >> zombie_count; cin.ignore();
        zombies.clear();
        for (int i = 0; i < zombie_count; i++) {
            int id, zx, zy, nx, ny;
            cin >> id >> zx >> zy >> nx >> ny; cin.ignore();
            zombies.emplace_back(zx, zy, id);
        }
        score = 0;
        gameOver = false;
    }
};

Entity GetClosest (const Entity &a, const vector <Entity> &S) {
    long long min_dist = INF;
    Entity who = S[0];

    for (const auto &it : S) {
        long long d = DistSq(a, it);
        if (d < min_dist) {
            min_dist = d;
            who = it;
        }
    }
    return who;
}

void moveZombies(GameState &G) {
    for (auto &zombie : G.zombies) {
        Entity target = GetClosest(zombie, G.humans);
        
        double dx = target.getx() - zombie.getx();
        double dy = target.gety() - zombie.gety();
        double dist = sqrt(DistSq(zombie, target));
        
        if (dist > 400) {
            dx = (dx / dist) * 400.0;
            dy = (dy / dist) * 400.0;
        }
        zombie.movex(dx);
        zombie.movey(dy);
    }
}

void moveAsh(GameState &G, int targetX, int targetY) {
    double dx = targetX - G.Ash.getx();
    double dy = targetY - G.Ash.gety();
    double dist = sqrt(pow(dx, 2) + pow(dy, 2));

    if (dist > 1000) {
        dx = (dx / dist) * 1000.0;
        dy = (dy / dist) * 1000.0;
    }
    G.Ash.movex(dx);
    G.Ash.movey(dy);
}

bool resolveCollisions(GameState &G) {
    vector<Entity> surviving_zombies;
    int zombies_killed_this_turn = 0;
    
    for(const auto& z : G.zombies) {
        if (DistSq(G.Ash, z) < 2000 * 2000)
            zombies_killed_this_turn++;
        else
            surviving_zombies.push_back(z);
    }
    
    if (zombies_killed_this_turn > 0) {
        for(int i = 0; i < zombies_killed_this_turn; ++ i )
             G.score += 10 * fib[i + 2];
    }

    G.zombies = surviving_zombies;

    vector<Entity> surviving_humans;
    for(const auto& h : G.humans) {
        bool eaten = false;
        
        for(const auto& z : G.zombies) {
            if (DistSq(h, z) < 400 * 400) {
                eaten = true;
                break;
            }
        }

        if (!eaten) 
            surviving_humans.push_back(h);
    }
    G.humans = surviving_humans;

    if (G.humans.empty()) {
        G.score = -1000000;
        return false;
    }

    if (G.zombies.empty())
        return false;
    return true;
}

LL RunSimulation2Zombie(GameState state, int firstMoveX, int firstMoveY) {
    moveZombies(state);
    moveAsh(state, firstMoveX, firstMoveY);
    if (!resolveCollisions(state)) return state.score + state.humans.size() * 1000;

    for (int t = 0; t < 25; t++) {
        if (state.zombies.empty()) break;

        moveZombies(state);
        
        Entity target = GetClosest(state.Ash, state.zombies); 
        // Entity target = state.zombies.front();
        moveAsh(state, target.getx(), target.gety());
        
        if (!resolveCollisions(state)) break;
    }
    
    state.score += state.humans.size() * 1000; 
    return state.score;
}

LL RunSimulation2Human(GameState state, int firstMoveX, int firstMoveY) {
    moveZombies(state);
    moveAsh(state, firstMoveX, firstMoveY);
    if (!resolveCollisions(state)) return state.score + state.humans.size() * 1000;

    for (int t = 0; t < 25; t++) {
        if (state.zombies.empty()) break;

        moveZombies(state);
        
        Entity target = GetClosest(state.Ash, state.humans); 
        moveAsh(state, target.getx(), target.gety());
        
        if (!resolveCollisions(state)) break;
    }
    
    state.score += state.humans.size() * 1000; 
    return state.score;
}

/*
    Solution idea:
        Generate a random position to move Ash to
        After that move, simulate the game by running two greedy approaches:
            1. Move to the closest zombie each time and kill it
            2. Move to the closest human and protect it
        After each simulation, see which one yields the best result and make your current move the random move from that simulation.
*/

void Play (GameState &initialState) {
    int bestX = initialState.Ash.getx();
    int bestY = initialState.Ash.gety();
    LL maxScore = -INF;
    // random_shuffle(initialState.zombies.begin(), initialState.zombies.end());
    // random_shuffle(initialState.humans.begin(), initialState.humans.end());

    for (int i = 0; i < SIMULATION_ITERATIONS; ++i) {
        int tx = Generate(0, 16000);
        int ty = Generate(0, 9000);

        LL currentScore = RunSimulation2Zombie(initialState, tx, ty);
        
        if (currentScore > maxScore) {
            maxScore = currentScore;
            bestX = tx;
            bestY = ty;
        }

        currentScore = RunSimulation2Human(initialState, tx, ty);
        if (currentScore > maxScore) {
            maxScore = currentScore;
            bestX = tx;
            bestY = ty;
        }
    }
    
    cout << bestX << " " << bestY << endl;
}

int main() {
    initFib();
    GameState G;
    while (1) {
        G.readInput();
        Play(G);
    }
}
