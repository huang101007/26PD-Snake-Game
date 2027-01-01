#include "app.h"
#include <algorithm>
#include <chrono>
#include <cmath>

// 取得各設定欄位允許的最小值
int fieldMin(int index)
{
    const int minimum[] = {MinWidth, MinHeight, MinTarget};
    return minimum[index];
}

int fieldMax(int index)
{
    const int maximum[] = {CC_W, CC_H, MaxTarget};
    return maximum[index];
}

// 設定滑桿的位置與大小
Rectangle sliderArea(int index)
{
    return {455, float(228 + index * 88), 225, 44};
}

// 根據不同頁面決定按鈕的位置與碰撞範圍
Rectangle buttonArea(Page page, int index)
{
    if (page == Page::Home) return {380, float(291 + 60 * index), 320, 54};
    int top = 350;
    if (page == Page::Setup || page == Page::Help || page == Page::Join)
        top = 532;
    if (page == Page::Result)
        top = 314;
    if (page == Page::Preview)
        top = 646;
    return {380, float(top + 70 * index), 320, 54};
}

// 回傳目前頁面的按鈕數量
int buttonCount(Page page)
{
    if (page == Page::Home) return 6;
    if (page == Page::Result)
        return 3;
    if (page == Page::Paused)
        return 2;
    if (page == Page::Playing)
        return 0;
    return 1;
}

// 根據頁面與索引取得按鈕文字
const char *buttonTitle(Page page, int index)
{
    const char *home[] = {"Classic", "Local Duel", "Host Game", "Join Game", "How to Play", "Quit"};
    const char *result[] = {"Play Again", "Main Menu", "Quit"};
    switch (page)
    {
    case Page::Home:
        return home[index];
    case Page::Result:
        return result[index];
    case Page::Join:
        return "Connect";
    case Page::Help:
        return "Back";
    case Page::Setup:
        return "Preview Map";
    case Page::Preview:
        return "Start Game";
    case Page::Paused:
        return index == 0 ? "Resume" : "Main Menu";
    default:
        return "";
    }
}

// 切換頁面並重設介面的操作狀態
void showPage(App &app, Page page)
{
    // 暫停與繼續保留不足一個 tick 的時間，其他切頁從零開始
    bool keepElapsed = page == Page::Paused ||
                       (app.page == Page::Paused && page == Page::Playing);

    if (page == Page::Home) closeRoom(app);
    app.page = page;
    app.selected = 0;
    app.replaceText = true;
    app.dragging = -1;

    if (!keepElapsed)
        app.elapsed = 0;

    app.error.clear();

    // 回到主選單或設定頁時清除舊遊戲資料
    if (page == Page::Home || page == Page::Setup)
        app.game = {};
}

// 讀取並驗證玩家輸入的遊戲設定
static bool readSettings(App &app, CCConfig &cfg)
{
    int values[3]{};
    for (int i = 0; i < 3; ++i)
    {
        const std::string &text = app.fields[i];

        // 確認輸入為一至兩位數的純數字
        if (text.size() <= 2 && !text.empty() &&
            text.find_first_not_of("0123456789") == std::string::npos)
        {
            values[i] = std::stoi(text);
        }

        // 若數值超出範圍，選取錯誤欄位並顯示提示
        if (values[i] < fieldMin(i) || values[i] > fieldMax(i))
        {
            app.selected = i;
            app.replaceText = true;
            app.error = "Enter a whole number from " + std::to_string(fieldMin(i)) + " to " + std::to_string(fieldMax(i)) + ".";
            return false;
        }
    }

    cfg = {uint8_t(values[0]), uint8_t(values[1]), values[2], app.duel};
    return true;
}

// 建立新的一局遊戲
void newRound(App &app, bool preview)
{
    CCConfig cfg{};
    if (!readSettings(app, cfg))
        return;

    // 使用時間戳記作為亂數種子（Random Seed）
    auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();

    cfg.lan = app.hosting;
    showPage(app, Page::Setup);

    // 初始化遊戲地圖與遊戲狀態
    if (!cc_reset(app.game, cfg, static_cast<unsigned int>(stamp)))
    {
        app.error = "Maximum target for this board is " + std::to_string(app.game.floorCount - StartLength) + ".";
        app.selected = 2;
        return;
    }

    if (app.hosting)
    {
        if (!app.room.host) openRoom(app);
        if (!app.room.host) return;
        if (app.room.connected) sendConfig(app);
    }
    app.ready[0] = app.ready[1] = false;
    showPage(app, preview || app.duel ? Page::Preview : Page::Playing);
}

// 執行目前頁面中指定按鈕的功能
static void activate(App &app, int index)
{
    switch (app.page)
    {
    case Page::Home:
        if (index < 3)
        {
            app.hosting = index == 2;
            app.duel = index != 0;
            showPage(app, Page::Setup);
        }
        else if (index == 3)
        {
            app.duel = true;
            showPage(app, Page::Join);
        }
        else if (index == 4)
            showPage(app, Page::Help);
        else
            app.quit = true;
        break;
    case Page::Join:
        if (!app.room.connecting && !app.room.connected) openRoom(app);
        break;
    case Page::Setup:
        newRound(app, true);
        break;
    case Page::Preview:
        if (!app.duel) showPage(app, Page::Playing);
        break;
    case Page::Paused:
        showPage(app, index == 0 ? Page::Playing : Page::Home);
        break;
    case Page::Result:
        if (index == 0 && app.room.connected)
            sendVote(app);
        else if (index == 0)
            newRound(app, false);
        else if (index == 1)
            showPage(app, Page::Home);
        else
            app.quit = true;
        break;
    case Page::Help:
        showPage(app, Page::Home);
        break;
    default:
        break;
    }
}

// 處理設定頁面的數值輸入與欄位切換
static void editField(App &app, int key)
{
    int i = app.selected;
    std::string &value = app.fields[i];
    app.error.clear();

    // 使用取餘數讓三個欄位循環切換
    if (key == KEY_TAB || key == KEY_DOWN || key == KEY_UP)
    {
        app.selected = (i + (key == KEY_UP ? 2 : 1)) % 3;
        app.replaceText = true;
    }
    else if (key == KEY_BACKSPACE || key == KEY_DELETE)
    {
        if (key == KEY_DELETE)
            value.clear();
        else if (!value.empty())
            value.pop_back();

        app.replaceText = false;
    }
    else if (key == KEY_LEFT || key == KEY_RIGHT)
    {
        // 左右方向鍵調整數值，clamp 防止超出範圍
        int number = value.empty() ? fieldMin(i) : std::stoi(value);
        number += key == KEY_LEFT ? -1 : 1;
        value = std::to_string(std::clamp(number, fieldMin(i), fieldMax(i)));
        app.replaceText = true;
    }
    else
    {
        // 將數字鍵盤的按鍵轉換成一般數字鍵
        if (key >= KEY_KP_0 && key <= KEY_KP_9)
            key = KEY_ZERO + key - KEY_KP_0;

        if (key >= KEY_ZERO && key <= KEY_NINE)
        {
            // 第一次輸入時覆蓋原有數值
            if (app.replaceText)
                value.clear();

            if (value.size() < 2)
                value += char(key);
            else
            {
                value.clear();
                app.error = "Use at most two digits.";
            }
            app.replaceText = false;
        }
        else if (key >= KEY_SPACE && key <= KEY_GRAVE)
        {
            value.clear();
            app.error = "Use digits only.";
        }
    }
}

// 根據目前頁面處理鍵盤事件
void handleKey(App &app, int key)
{
    // ESC 負責暫停、繼續或返回其他頁面
    if (key == KEY_ESCAPE)
    {
        if (app.page == Page::Playing)
            showPage(app, Page::Paused);
        else if (app.page == Page::Paused)
            showPage(app, Page::Playing);
        else if (app.page == Page::Preview && !app.game.view.cfg.lan)
            showPage(app, Page::Setup);
        else if (app.page == Page::Home)
            app.selected = 5;
        else
            showPage(app, Page::Home);
    }
    else if (app.page == Page::Join)
    {
        if (app.room.connecting || app.room.connected) return;
        if (key == KEY_ENTER || key == KEY_KP_ENTER) return openRoom(app);
        if (key >= KEY_KP_0 && key <= KEY_KP_9) key = KEY_ZERO + key - KEY_KP_0;
        if (key == KEY_KP_DECIMAL) key = KEY_PERIOD;
        if (key == KEY_DELETE || key == KEY_BACKSPACE)
        {
            if (key == KEY_DELETE) app.ip.clear();
            else if (!app.ip.empty()) app.ip.pop_back();
        }
        else if ((key >= KEY_ZERO && key <= KEY_NINE) || key == KEY_PERIOD)
        {
            if (app.replaceText) app.ip.clear();
            if (app.ip.size() < 15) app.ip += char(key);
        }
        else return;
        app.error.clear();
        app.replaceText = false;
    }
    else if (app.page == Page::Preview && app.game.view.cfg.lan)
    {
        if (key == KEY_E && app.room.host) showPage(app, Page::Setup);
        else if (app.room.connected && (app.room.host || app.room.hasSnapshot) &&
                 (key == KEY_ENTER || key == KEY_KP_ENTER || key == KEY_W || key == KEY_UP))
            sendVote(app);
    }
    else if (app.duel && app.page == Page::Preview)
    {
        if (key == KEY_W) app.ready[0] = true;
        if (key == KEY_UP) app.ready[1] = true;
        if (app.ready[0] && app.ready[1]) showPage(app, Page::Playing);
    }
    else if (app.page == Page::Playing)
    {
        const int wasd[] = {KEY_W, KEY_D, KEY_S, KEY_A};
        const int arrows[] = {KEY_UP, KEY_RIGHT, KEY_DOWN, KEY_LEFT};
        for (int d = 0; d < 4; ++d)
        {
            if (app.room.connected)
            {
                if ((key == wasd[d] || key == arrows[d]) && app.game.view.phase == CC_PLAY)
                    sendTurn(app, d);
                continue;
            }
            if (key == wasd[d]) cc_submit(app.game, d);
            if (key == arrows[d]) cc_submit(app.game, d, app.duel ? 1 : 0);
        }
        if (!app.duel && key == KEY_SPACE) showPage(app, Page::Paused);
    }
    else if (key == KEY_SPACE && app.page == Page::Paused)
    {
        showPage(app, Page::Playing);
    }
    else if (key == KEY_ENTER || key == KEY_KP_ENTER)
    {
        activate(app, app.selected);
    }
    else if (app.page == Page::Setup)
    {
        editField(app, key);
    }
    else
    {
        // 循環選擇選單中的按鈕
        int count = buttonCount(app.page);
        if (key == KEY_UP || key == KEY_W)
            app.selected = (app.selected + count - 1) % count;
        if (key == KEY_DOWN || key == KEY_S)
            app.selected = (app.selected + 1) % count;
    }
}

// 處理滑鼠點擊、移動及滑桿拖曳
void handleMouse(App &app, Vector2 mouse, bool moved, bool clicked, bool held)
{
    if (app.page == Page::Setup)
    {
        // 放開滑鼠時停止拖曳
        if (!held)
            app.dragging = -1;

        for (int i = 0; i < 3; ++i)
        {
            Rectangle slider = sliderArea(i);

            // 判斷滑鼠是否點擊數值輸入框
            if (clicked && CheckCollisionPointRec(mouse, {715, slider.y, 85, 44}))
            {
                app.selected = i;
                app.replaceText = true;
            }

            if (clicked && CheckCollisionPointRec(mouse, slider))
                app.dragging = i;

            if (app.dragging == i)
            {
                // 將滑鼠位置轉換成 0~1 的比例，再映射至數值範圍
                float ratio = std::clamp((mouse.x - slider.x) / slider.width, 0.f, 1.f);
                int value = fieldMin(i) + int(std::round(ratio * (fieldMax(i) - fieldMin(i))));

                app.fields[i] = std::to_string(value);
                app.selected = i;
                app.error.clear();
                app.replaceText = true;
                return;
            }
        }
    }

    if (app.duel && app.page == Page::Preview) return;
    // 檢查滑鼠是否碰到任一按鈕
    for (int i = 0; i < buttonCount(app.page); ++i)
    {
        if (!CheckCollisionPointRec(mouse, buttonArea(app.page, i)))
            continue;

        // 滑鼠有移動才更新選取狀態，避免干擾鍵盤操作
        if (app.page != Page::Setup && moved)
            app.selected = i;

        if (clicked)
            activate(app, i);

        return;
    }
}

// 使用固定時間步長（Fixed Timestep）更新遊戲
void updateGame(App &app, double seconds)
{
    // The guest only displays snapshots. The host advances both players together.
    if (app.room.connected && !app.room.host) return;
    if (app.page != Page::Playing && !(app.duel && app.page == Page::Paused))
        return;

    // 將經過的秒數轉換成應執行的 tick 數量
    app.elapsed += seconds * CC_HZ;

    // 執行所有累積完成的 tick，保留不足一個 tick 的時間
    while (app.elapsed >= 1.0 && app.game.view.phase != CC_END)
    {
        cc_step(app.game);
        if (app.room.host && (app.game.tick % (CC_HZ / 20) == 0 || app.game.view.phase == CC_END))
            sendSnapshot(app);
        app.elapsed -= 1.0;
    }

    // 遊戲結束後切換至結算畫面
    if (app.game.view.phase == CC_END)
        showPage(app, Page::Result);
}