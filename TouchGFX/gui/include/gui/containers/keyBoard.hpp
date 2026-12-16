#ifndef KEYBOARD_HPP
#define KEYBOARD_HPP

#include <gui_generated/containers/keyBoardBase.hpp>

class keyBoard : public keyBoardBase
{
public:
    keyBoard();
    virtual ~keyBoard() {}

    virtual void initialize();
protected:
};

#endif // KEYBOARD_HPP
