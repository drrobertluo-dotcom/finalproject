#include "Application.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>

// Constructor
Application::Application()
    : bobcat::Application_(), window(nullptr), menu(nullptr),
      currentMode(WORDLE_5), gridRows(5), gridCols(5), currentTry(0),
      maxTries(5) {
    // Seed random number generator
    srand(static_cast<unsigned>(time(nullptr)));
    // Load dictionary
    loadDictionary();
    // Create main window
    window = new bobcat::Window(600, 570, "Bobcat UI - Demo & Wordle");
    // Begin window - this sets Fl_Group::current() for auto-parenting
    window->begin();
    // Create menu - it will be auto-parented to the window
    menu = new bobcat::Menu();
    // Create menu items
    instructionsItem = new bobcat::MenuItem("Help/Instructions");
    instructionsItem->onClick(std::bind(&Application::onInstructionsMenuClicked,
                                        this, std::placeholders::_1));
    solutionItem = new bobcat::MenuItem("Help/Solution");
    solutionItem->onClick(std::bind(&Application::solutionMenuClicked, this,
                                    std::placeholders::_1));
    wordle4Item = new bobcat::MenuItem("Game/Wordle 4-Letter");
    wordle4Item->onClick(std::bind(&Application::onWordle4MenuClicked, this,
                                   std::placeholders::_1));
    wordle5Item = new bobcat::MenuItem("Game/Wordle 5-Letter");
    wordle5Item->onClick(std::bind(&Application::onWordle5MenuClicked, this,
                                   std::placeholders::_1));
    // Add items to menu
    menu->addItem(wordle4Item);
    menu->addItem(wordle5Item);
    menu->addItem(instructionsItem);
    menu->addItem(solutionItem);
    // Create other widgets (they will auto-parent to window)
    createWidgets();
    // End window - no more auto-parenting
    window->end();
    // Make window resizable from any corner
    window->resizable(window);
    window->show();
    // Set minimum size to prevent window from being too small
    window->size_range(200, 200); // min width, min height
    // Start in 5-letter Wordle mode
    switchToWordle(5);
}

void Application::createWidgets() { createWordleWidgets(); }

void Application::createWordleWidgets() {
    int w = window->w();
    // Wordle label (centered)
    // Widgets are auto-added to window since we're between begin() and end()
    wordleLabel = new bobcat::TextBox(20, 35, w - 40, 25);
    wordleLabel->align(FL_ALIGN_CENTER);
    wordleLabel->labelfont(FL_BOLD);
    wordleLabel->labelsize(14);
    // Result label (centered)
    resultLabel = new bobcat::TextBox(20, 340, w - 40, 25);
    resultLabel->align(FL_ALIGN_CENTER);
    resultLabel->labelsize(12);
    resultLabel->labelcolor(fl_rgb_color(33, 150, 243));
    // Clear button (centered)
    int buttonWidth = 120;
    int clearButtonX = (w - buttonWidth) / 2;
    clearButton =
        new bobcat::Button(clearButtonX, 370, buttonWidth, 40, "Clear All");
    clearButton->color(fl_rgb_color(211, 211, 211));
    clearButton->labelsize(14);
    clearButton->onClick([this](bobcat::Widget *w) { this->onClearClicked(); });
}

// Menu item callback implementations
void Application::onInstructionsMenuClicked(bobcat::Widget *w) {
    showInstructionsDialog();
}
void Application::solutionMenuClicked(bobcat::Widget *w) {
    showSolutionDialog();
}

void Application::onWordle4MenuClicked(bobcat::Widget *w) { switchToWordle(4); }

void Application::onWordle5MenuClicked(bobcat::Widget *w) { switchToWordle(5); }
void Application::showSolutionDialog() {
    bobcat::Window *solution = new bobcat::Window(500, 450, "Solution");
    solution->set_modal();
    solution->begin();
    std::string solutioninstructions = "SOLUTION:\n\n" + targetWord;
    bobcat::TextBox *instructionsText =
        new bobcat::TextBox(20, 20, 460, 360, solutioninstructions);
    instructionsText->align(FL_ALIGN_TOP_LEFT | FL_ALIGN_WRAP |
                            FL_ALIGN_INSIDE);
    instructionsText->labelsize(13);
    instructionsText->box(FL_FLAT_BOX);
    // OK button
    bobcat::Button *okButton = new bobcat::Button(200, 390, 100, 40, "OK");
    okButton->onClick([solution](bobcat::Widget *w) { solution->hide(); });
    solution->end();
    solution->show();
    // Wait for solution to close, then delete it
    while (solution->shown()) {
        Fl::wait();
    }
    delete solution;
}
void Application::showInstructionsDialog() {
    // Create a popup window
    bobcat::Window *dialog = new bobcat::Window(500, 450, "How to Play Wordle");
    dialog->set_modal();
    dialog->begin();
    // Instructions text
    std::string instructions =
        "HOW TO PLAY WORDLE\n\n"
        "Objective:\n"
        "Guess the hidden word in 5 tries or less!\n\n"
        "How to Play:\n"
        "1. Select either 4-letter or 5-letter mode from the menu\n"
        "2. Click the keyboard letters to spell your guess\n"
        "3. When you complete a word, it checks automatically\n"
        "4. Use the Back key to delete letters\n\n"
        "Color Feedback:\n"
        "• GREEN - Letter is correct and in the right position\n"
        "• BROWN - Letter is in the word but wrong position\n"
        "• BLUE - Letter is not in the word\n\n"
        "Click 'Clear All' to start a new game with a new word!\n\n"
        "Good luck!";
    bobcat::TextBox *instructionsText =
        new bobcat::TextBox(20, 20, 460, 360, instructions);
    instructionsText->align(FL_ALIGN_TOP_LEFT | FL_ALIGN_WRAP |
                            FL_ALIGN_INSIDE);
    instructionsText->labelsize(13);
    instructionsText->box(FL_FLAT_BOX);
    // OK button
    bobcat::Button *okButton = new bobcat::Button(200, 390, 100, 40, "OK");
    okButton->onClick([dialog](bobcat::Widget *w) { dialog->hide(); });
    dialog->end();
    dialog->show();
    // Wait for dialog to close, then delete it
    while (dialog->shown()) {
        Fl::wait();
    }
    delete dialog;
}

void Application::switchToWordle(int letters) {
    currentMode = (letters == 4) ? WORDLE_4 : WORDLE_5;
    gridCols = letters;
    gridRows = 5;
    maxTries = 5;
    // Show Wordle widgets
    wordleLabel->show();
    clearButton->show();
    resultLabel->show();
    // Create grid if not exists, otherwise just update it
    if (displayGrid.empty()) {
        recreateWordleGrid();
    } else {
        updateGridForMode();
    }
    // Recreate keyboard if not exists
    if (keyboardButtons.empty()) {
        recreateKeyboard();
    } else {
        // Show keyboard
        for (auto btn : keyboardButtons) {
            btn->show();
        }
    }
    // Pick new target word
    pickRandomTargetWord();
    // Update label
    char labelText[100];
    snprintf(labelText, sizeof(labelText),
             "Wordle mode! Guess the %d-letter word!", letters);
    wordleLabel->label(labelText);
    // Reset game state
    displayText = "";
    currentTry = 0;
    resultLabel->label("");
    window->redraw();
}

void Application::recreateWordleGrid() {
    // Clear existing grid
    for (auto btn : displayGrid) {
        window->remove(btn);
        delete btn;
    }
    displayGrid.clear();
    // Always create a 5x5 grid
    int buttonSize = 55;
    int spacing = 5;
    int gridWidth = 5 * buttonSize + 4 * spacing; // Total width of 5 columns
    int startX = (window->w() - gridWidth) / 2;   // Center horizontally
    int startY = 70;
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 5; col++) {
            int x = startX + col * (buttonSize + spacing);
            int y = startY + row * (buttonSize + spacing);
            // Use bobcat::Button
            bobcat::Button *btn =
                new bobcat::Button(x, y, buttonSize, buttonSize, "");
            btn->box(FL_BORDER_BOX);
            btn->color(fl_rgb_color(250, 250, 250));
            displayGrid.push_back(btn);
            window->add(btn); // Add to window first so parent() is set
            btn->align(FL_ALIGN_CENTER |
                       FL_ALIGN_INSIDE); // Now safe to call parent()->redraw()
            btn->labelsize(20);          // Now safe to call parent()->redraw()
            btn->labelfont(FL_BOLD);     // Now safe to call parent()->redraw()
            btn->show();
        }
    }
    // Update grid based on current mode
    updateGridForMode();
}

void Application::updateGridForMode() {
    // For 4-letter mode, grey out the 5th column
    // For 5-letter mode, enable all columns
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 5; col++) {
            int idx = row * 5 + col;
            if (col == 4 && gridCols == 4) {
                // Grey out 5th column for 4-letter mode
                displayGrid[idx]->color(fl_rgb_color(200, 200, 200));
                displayGrid[idx]->deactivate();
                displayGrid[idx]->label("");
            } else {
                // Enable for active columns
                displayGrid[idx]->color(fl_rgb_color(250, 250, 250));
                displayGrid[idx]->activate();
                displayGrid[idx]->label("");
            }
            displayGrid[idx]->show(); // Make sure it's visible
            displayGrid[idx]->redraw();
        }
    }
}

void Application::recreateKeyboard() {
    // Clear existing keyboard
    for (auto btn : keyboardButtons) {
        window->remove(btn);
        delete btn;
    }
    keyboardButtons.clear();
    // Create keyboard
    const char *keys[] = {"Q", "W", "E", "R", "T", "Y",    "U",
                          "I", "O", "P", "A", "S", "D",    "F",
                          "G", "H", "J", "K", "L", "Z",    "X",
                          "C", "V", "B", "N", "M", "Back", "Enter"};
    int numKeys = sizeof(keys) / sizeof(keys[0]);
    int startY = 420;
    int buttonWidth = 40;
    int buttonHeight = 40;
    int spacing = 5;
    // Calculate keyboard width and center it
    int keyboardWidth = 10 * buttonWidth + 9 * spacing; // Row 1 is widest
    int baseOffset = (window->w() - keyboardWidth) / 2;
    int row = 0;
    int col = 0;
    int maxCols[] = {10, 9, 10};
    int rowOffsets[] = {baseOffset, baseOffset + 20, baseOffset};
    for (int i = 0; i < numKeys; i++) {
        if (col >= maxCols[row]) {
            row++;
            col = 0;
        }
        int width = buttonWidth;
        int extraSpacing = 0;
        if (strcmp(keys[i], "Back") == 0 || strcmp(keys[i], "Enter") == 0) {
            width = buttonWidth * 1.5;
        }
        // Add extra spacing before Enter key (after Back key)
        if (strcmp(keys[i], "Enter") == 0) {
            extraSpacing = 15; // Extra gap between Back and Enter
        }
        int x = rowOffsets[row] + col * (buttonWidth + spacing) + extraSpacing;
        int y = startY + row * (buttonHeight + spacing);
        bobcat::Button *btn =
            new bobcat::Button(x, y, width, buttonHeight, keys[i]);
        btn->color(fl_rgb_color(211, 211, 211));
        // Capture the key label by value, not the button pointer
        std::string keyLabel = keys[i];
        btn->onClick([this, keyLabel](bobcat::Widget *w) {
            this->onKeyboardClicked(keyLabel);
        });
        keyboardButtons.push_back(btn);
        window->add(btn);   // Add to window first so parent() is set
        btn->labelsize(12); // Now safe to call parent()->redraw()
        btn->show();
        col++;
    }
}

// Wordle game methods
void Application::loadDictionary() {
    // 200 common 4-letter words
    fourLetterWords = {
        "ABLE", "BACK", "BALL", "BAND", "BASE", "BEAT", "BEEN",  "BEST", "BILL",
        "BLOW", "BLUE", "BOAT", "BODY", "BOOK", "BORN", "BOTH",  "BUSY", "CALL",
        "CAME", "CAMP", "CARD", "CARE", "CASE", "CAST", "CITY",  "CLUB", "COLD",
        "COME", "COOL", "COPY", "COST", "DARK", "DATA", "DATE",  "DEAD", "DEAL",
        "DEAR", "DEEP", "DIRT", "DOES", "DONE", "DOOR", "DOWN",  "DRAW", "DREW",
        "DROP", "EACH", "EASY", "EDGE", "EVEN", "EVER", "FACE",  "FACT", "FAIR",
        "FALL", "FARM", "FAST", "FEAR", "FEEL", "FEET", "FELL",  "FELT", "FILE",
        "FILL", "FILM", "FIND", "FINE", "FIRE", "FIRM", "FISH",  "FIVE", "FLAT",
        "FLOW", "FOOD", "FOOT", "FORM", "FOUR", "FREE", "FROM",  "FULL", "FUND",
        "GAME", "GAVE", "GIRL", "GIVE", "GLAD", "GOAL", "GOES",  "GOLD", "GONE",
        "GOOD", "GRAY", "GREW", "GROW", "HAIR", "HALF", "HALL",  "HAND", "HARD",
        "HAVE", "HEAD", "HEAR", "HEAT", "HELD", "HELP", "HERE",  "HIDE", "HIGH",
        "HOLD", "HOME", "HOPE", "HOUR", "HUGE", "HUNG", "IDEA",  "INTO", "IRON",
        "ITEM", "JOIN", "JUMP", "JUST", "KEEP", "KEPT", "KIND",  "KING", "KNEW",
        "KNOW", "LACK", "LADY", "LAND", "LAST", "LATE", "LEAD",  "LEFT", "LESS",
        "LIFE", "LIKE", "LINE", "LIST", "LIVE", "LONG", "LOOK",  "LOST", "LOTS",
        "LOVE", "MADE", "MAIN", "MAKE", "MALE", "MANY", "MARK",  "MASS", "MEAN",
        "MEET", "MILE", "MIND", "MINE", "MISS", "MODE", "MOOD",  "MORE", "MOST",
        "MOVE", "MUCH", "MUST", "NAME", "NEAR", "NEED", "NEVER", "NEWS", "NEXT",
        "NICE", "NOTE", "ONCE", "ONLY", "OPEN", "OVER", "PAGE",  "PAID", "PAIN",
        "PAIR", "PARK", "PART", "PASS", "PAST", "PATH", "PICK",  "PLAN", "PLAY",
        "PLUS", "POOR", "PORT", "POST", "PULL", "PUSH", "RACE",  "RAIN", "RANK",
        "RATE", "READ"};
    // 200 common 5-letter words
    fiveLetterWords = {
        "ABOUT", "ABOVE", "ABUSE", "ADMIT", "ADOPT", "ADULT", "AFTER", "AGAIN",
        "AGENT", "AGREE", "AHEAD", "ALARM", "ALBUM", "ALERT", "ALIGN", "ALIKE",
        "ALIVE", "ALLOW", "ALONE", "ALONG", "ALTER", "ANGEL", "ANGER", "ANGLE",
        "ANGRY", "APART", "APPLE", "APPLY", "ARENA", "ARGUE", "ARISE", "ARRAY",
        "ARROW", "ASIDE", "ASSET", "AUDIO", "AVOID", "AWARD", "AWARE", "BADLY",
        "BAKER", "BASES", "BASIC", "BASIN", "BASIS", "BEACH", "BEGAN", "BEGIN",
        "BEING", "BELOW", "BENCH", "BILLY", "BIRTH", "BLACK", "BLADE", "BLAME",
        "BLANK", "BLIND", "BLOCK", "BLOOD", "BLOWN", "BOARD", "BOOST", "BOOTH",
        "BOUND", "BRAIN", "BRAND", "BRAVE", "BREAD", "BREAK", "BREED", "BRIEF",
        "BRING", "BROAD", "BROKE", "BROWN", "BUILD", "BUILT", "BUYER", "CABLE",
        "CALIF", "CARRY", "CATCH", "CAUSE", "CHAIN", "CHAIR", "CHAOS", "CHARM",
        "CHART", "CHASE", "CHEAP", "CHECK", "CHESS", "CHEST", "CHIEF", "CHILD",
        "CHINA", "CHOSE", "CIVIL", "CLAIM", "CLASS", "CLEAN", "CLEAR", "CLICK",
        "CLIMB", "CLOCK", "CLOSE", "CLOTH", "CLOUD", "COACH", "COAST", "COULD",
        "COUNT", "COURT", "COVER", "CRACK", "CRAFT", "CRASH", "CRAZY", "CREAM",
        "CRIME", "CROSS", "CROWD", "CROWN", "CRUDE", "CURVE", "CYCLE", "DAILY",
        "DANCE", "DATED", "DEALT", "DEATH", "DEBUT", "DELAY", "DELTA", "DENSE",
        "DEPTH", "DOING", "DOUBT", "DOZEN", "DRAFT", "DRAMA", "DRANK", "DRAWN",
        "DREAM", "DRESS", "DRILL", "DRINK", "DRIVE", "DROVE", "DYING", "EAGER",
        "EARLY", "EARTH", "EIGHT", "ELECT", "EMPTY", "ENEMY", "ENJOY", "ENTER",
        "ENTRY", "EQUAL", "ERROR", "EVENT", "EVERY", "EXACT", "EXIST", "EXTRA",
        "FAITH", "FALSE", "FAULT", "FIBER", "FIELD", "FIFTH", "FIFTY", "FIGHT",
        "FINAL", "FIRST", "FIXED", "FLASH", "FLEET", "FLOOR", "FLUID", "FOCUS",
        "FORCE", "FORTH", "FORTY", "FORUM", "FOUND", "FRAME", "FRANK", "FRAUD",
        "FRESH", "FRONT", "FRUIT", "FULLY", "FUNNY", "GIANT", "GIVEN", "GLASS"};
    printf("Loaded %zu 4-letter words and %zu 5-letter words\n",
           fourLetterWords.size(), fiveLetterWords.size());
}

void Application::pickRandomTargetWord() {
    if (gridCols == 4 && !fourLetterWords.empty()) {
        int index = rand() % fourLetterWords.size();
        targetWord = fourLetterWords[index];
    } else if (gridCols == 5 && !fiveLetterWords.empty()) {
        int index = rand() % fiveLetterWords.size();
        targetWord = fiveLetterWords[index];
    } else {
        targetWord = (gridCols == 4) ? "WORD" : "WORLD";
    }
    printf("Target word: %s\n", targetWord.c_str());
}

void Application::onKeyboardClicked(const std::string &key) {
    // Make sure window has focus
    window->take_focus();
    printf("Key clicked: %s, displayText before: '%s'\n", key.c_str(),
           displayText.c_str());
    if (currentTry >= maxTries) {
        return;
    }
    if (key == "Enter") {
        // Enter key now just manually triggers check if row is complete
        int currentRow = currentTry;
        int startIdx = currentRow * 5; // Always 5 columns
        bool rowComplete = true;
        for (int i = 0; i < gridCols; i++) {
            if (displayGrid[startIdx + i]->label().empty()) {
                rowComplete = false;
                break;
            }
        }
        if (rowComplete) {
            checkWordleMatch();
        }
    } else if (key == "Back") {
        // Remove last character
        if (!displayText.empty()) {
            displayText.pop_back();
            updateDisplayGrid();
        }
    } else {
        // Add letter
        if (displayText.length() < static_cast<size_t>(gridRows * gridCols)) {
            displayText += key[0];
            printf("Added letter: %c, displayText now: '%s'\n", key[0],
                   displayText.c_str());
            updateDisplayGrid();
            // Auto-check when current row is complete
            int currentRow = currentTry;
            int startIdx = currentRow * gridCols;
            int endIdx = startIdx + gridCols;
            // Check if we just completed the current row
            if (displayText.length() == static_cast<size_t>(endIdx)) {
                checkWordleMatch();
            }
        }
    }
}

void Application::onClearClicked() {
    displayText = "";
    currentTry = 0;
    resultLabel->label("");
    // Reset all grid buttons
    for (auto btn : displayGrid) {
        btn->label("");
        btn->color(fl_rgb_color(250, 250, 250));
        btn->redraw();
    }
    // Update grid for current mode (grey out 5th column if in 4-letter mode)
    updateGridForMode();
    // Reset keyboard colors
    for (auto btn : keyboardButtons) {
        btn->color(fl_rgb_color(211, 211, 211));
        btn->redraw();
    }
    // Pick new word
    pickRandomTargetWord();
    window->redraw();
}

void Application::updateDisplayGrid() {
    // Update only the active columns (first gridCols columns of each row)
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 5; col++) {
            int gridIdx = row * 5 + col;        // Grid is always 5 columns
            int textIdx = row * gridCols + col; // Text uses gridCols
            if (col < gridCols && textIdx < (int)displayText.length()) {
                std::string labelStr(1, displayText[textIdx]);
                displayGrid[gridIdx]->label(labelStr);
                displayGrid[gridIdx]->redraw();
                displayGrid[gridIdx]->show(); // Ensure visible
            } else if (col < gridCols) {
                displayGrid[gridIdx]->label("");
                displayGrid[gridIdx]->redraw();
                displayGrid[gridIdx]->show(); // Ensure visible
            }
        }
    }
    // Force immediate update
    window->redraw();
    Fl::flush();
}

void Application::checkWordleMatch() {
    int currentRow = currentTry;
    int startIdx = currentRow * 5; // Grid is always 5 columns
    // Get the word from current row
    std::string guessWord = "";
    for (int i = 0; i < gridCols; i++) {
        guessWord += displayGrid[startIdx + i]->label();
    }
    // Check for exact match
    bool isMatch = (guessWord == targetWord);
    // Color the buttons
    std::vector<bool> targetUsed(gridCols, false);
    std::vector<int> colors(gridCols, 0); // 0=gray, 1=brown, 2=green
    // First pass: mark exact matches
    for (int i = 0; i < gridCols; i++) {
        if (guessWord[i] == targetWord[i]) {
            colors[i] = 2; // Green
            targetUsed[i] = true;
        }
    }
    // Second pass: mark letters in wrong position
    for (int i = 0; i < gridCols; i++) {
        if (colors[i] == 2)
            continue; // Already green
        for (int j = 0; j < gridCols; j++) {
            if (!targetUsed[j] && guessWord[i] == targetWord[j]) {
                colors[i] = 1; // Brown
                targetUsed[j] = true;
                break;
            }
        }
    }
    // Apply colors
    for (int i = 0; i < gridCols; i++) {
        if (colors[i] == 2) {
            displayGrid[startIdx + i]->color(WORDLE_GREEN); // Correct position
        } else if (colors[i] == 1) {
            displayGrid[startIdx + i]->color(WORDLE_BROWN); // Wrong position
        } else {
            displayGrid[startIdx + i]->color(WORDLE_LIGHT_BLUE); // Not in word
        }
        displayGrid[startIdx + i]->redraw();
    }
    currentTry++;
    if (isMatch) {
        showGameEndDialog(true, currentTry);
    } else if (currentTry >= maxTries) {
        showGameEndDialog(false);
    }
}

void Application::showGameEndDialog(bool isWin, int tries) {
    char message[200];
    const char *title;
    if (isWin) {
        snprintf(message, sizeof(message),
                 "Congratulations! You guessed the word '%s' in %d %s!",
                 targetWord.c_str(), tries, (tries == 1) ? "try" : "tries");
        title = "You Won!";
    } else {
        snprintf(message, sizeof(message),
                 "Game Over! The word was: %s\n\nTry again!",
                 targetWord.c_str());
        title = "Game Over";
    }
    bobcat::showMessage(message, title);
    // Reset game
    onClearClicked();
}
