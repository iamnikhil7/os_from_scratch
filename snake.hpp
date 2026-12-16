#ifndef __SNAKE_H
#define __SNAKE_H

// Snake in VGA text mode. Each cell of the board is two characters wide,
// because text mode characters are about twice as tall as they are wide.
namespace Snake
{
    int Play();   // returns the final score
    int Best();
}

#endif
