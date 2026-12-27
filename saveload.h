#ifndef SAVELOAD_H
#define SAVELOAD_H

#include<string>
#include"game.h"
using namespace std;

class saveload{
public:
    static bool save(const game& g,const string& path);
    static bool load(game& g,const string& path);
};

#endif