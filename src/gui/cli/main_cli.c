#include "UI.h"

extern void userInput(UserAction_t action, bool hold);
extern GameInfo_t updateCurrentState();
extern void init_state();

int main() {
  initscr();
  noecho();
  cbreak();
  keypad(stdscr, TRUE);
  nodelay(stdscr, TRUE);
  curs_set(0);

  UI_t ui = init_ui();
  init_state();

  while (1) {
    int ch;
    while ((ch = getch()) != ERR) {
      if (ch == KEY_UP)
        userInput(Up, false);
      else if (ch == KEY_DOWN)
        userInput(Down, false);
      else if (ch == KEY_LEFT)
        userInput(Left, false);
      else if (ch == KEY_RIGHT)
        userInput(Right, false);
      else if (ch == ' ')
        userInput(Action, false);
      else if (ch == 'p' || ch == 'P')
        userInput(Pause, false);
      else if (ch == 's' || ch == 'S' || ch == '\n')
        userInput(Start, false);
      else if (ch == 'q' || ch == 'Q') {
        userInput(Terminate, false);
        destroy_ui(&ui);
        endwin();
        return 0;
      }
    }

    GameInfo_t info = updateCurrentState();
    render(&ui, info, false);

    napms(33);  // ~30 FPS
  }

  destroy_ui(&ui);
  endwin();
  return 0;
}