#ifndef APPLICATION_H
#define APPLICATION_H

#include <bobcat_ui/all.h>
#include <bobcat_ui/button.h>
#include <bobcat_ui/menu.h>
#include <bobcat_ui/textbox.h>
#include <bobcat_ui/window.h>
#include <string>
#include <vector>

// Wordle color constants
inline const Fl_Color WORDLE_GREEN =
    fl_rgb_color(76, 175, 80); // Correct position
inline const Fl_Color WORDLE_BROWN = fl_rgb_color(121, 85, 72); // Wrong
                                                                // position
inline const Fl_Color WORDLE_LIGHT_BLUE =
    fl_rgb_color(173, 216, 230); // Not in word

/**
 * Application - Bobcat UI Wordle Game
 *
 * A complete Wordle game implementation with:
 * - 4-letter and 5-letter word modes
 * - Color-coded feedback
 * - Interactive keyboard
 * - Win/lose dialogs
 */
class Application : public bobcat::Application_ {
public:
    // Main window
    bobcat::Window *window;

private:
    // Menu bar and items
    bobcat::Menu *menu;
    bobcat::MenuItem *instructionsItem;
    bobcat::MenuItem *solutionItem;
    bobcat::MenuItem *wordle4Item;
    bobcat::MenuItem *wordle5Item;
    // Wordle game widgets
    bobcat::TextBox *wordleLabel;
    bobcat::Button *clearButton;
    bobcat::TextBox *resultLabel;
    std::vector<bobcat::Button *> displayGrid;
    std::vector<bobcat::Button *> keyboardButtons;
    // Current mode
    enum Mode { WORDLE_4, WORDLE_5 };
    Mode currentMode;
    // Wordle game state
    std::string displayText;
    int gridRows;
    int gridCols;
    int currentTry;
    int maxTries;
    std::vector<std::string> fourLetterWords;
    std::vector<std::string> fiveLetterWords;
    std::string targetWord;

public:
    // Constructor
    Application();

private:
    // Widget creation methods
    void createMenu();
    void createWidgets();
    void createWordleWidgets();
    // Mode switching methods
    void switchToWordle(int letters);
    void showInstructionsDialog();
    // Menu item callbacks
    void onInstructionsMenuClicked(bobcat::Widget *w);
    void solutionMenuClicked(bobcat::Widget *w);
    void onWordle4MenuClicked(bobcat::Widget *w);
    void onWordle5MenuClicked(bobcat::Widget *w);
    // Widget management
    void recreateWordleGrid();
    void updateGridForMode();
    void showSolutionDialog();
    void recreateKeyboard();
    // Wordle game methods
    void loadDictionary();
    void pickRandomTargetWord();
    void onKeyboardClicked(const std::string &key);
    void onClearClicked();
    void updateDisplayGrid();
    void checkWordleMatch();
    void showGameEndDialog(bool isWin, int tries = 0);
};

#endif // APPLICATION_H