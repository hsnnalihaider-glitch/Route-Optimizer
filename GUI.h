#pragma once
/*
 * ================================================================
 *  GUI.h  —  SFML Graphical Interface
 * ================================================================
 *  Window: 1400 x 900 px
 *  Left panel (0–920):   Pakistan city map
 *  Right panel (920–1400): Order/Rider info + buttons
 *
 *  Colors:
 *   Background:  #0D1117  (near-black)
 *   Road:        #2A3F5A  (steel blue)
 *   City node:   #4FC3F7  (cyan)
 *   Path:        #FFD700  (gold, animated pulse)
 *   Rider avail: #66BB6A  (green)
 *   Rider busy:  #EF5350  (red)
 *   Order pending:#FFA726 (orange)
 *   Order active: #42A5F5 (blue)
 *   Order done:  #78909C  (grey)
 *   Panel bg:    #161B22
 *   Button:      #1F2D3D
 *   Accent:      #58A6FF
 * ================================================================
 */

#include "App.h"
#include "OrderList.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>

// ─── Color palette ───────────────────────────────────────────
namespace C {
    const sf::Color BG        {13,  17,  23};
    const sf::Color PANEL     {22,  27,  34};
    const sf::Color ROAD      {42,  63,  90};
    const sf::Color ROAD_LBL  {80, 110, 140};
    const sf::Color CITY      {79, 195, 247};
    const sf::Color CITY_BDR  {178, 235, 242};
    const sf::Color CITY_TXT  {220, 240, 255};
    const sf::Color PATH      {255, 215,   0};
    const sf::Color PATH_ALT  {255, 150,  50};
    const sf::Color RDR_FREE  {102, 187, 106};
    const sf::Color RDR_BUSY  {239,  83,  80};
    const sf::Color ORD_PEND  {255, 167,  38};
    const sf::Color ORD_ACTV  { 66, 165, 245};
    const sf::Color ORD_DONE  {120, 144, 156};
    const sf::Color BUTTON    { 31,  45,  61};
    const sf::Color BTN_HOV   { 48,  72, 100};
    const sf::Color BTN_TXT   {200, 220, 240};
    const sf::Color ACCENT    { 88, 166, 255};
    const sf::Color WHITE     {255, 255, 255};
    const sf::Color DIM       {100, 115, 130};
    const sf::Color SEP       { 40,  55,  70};
}

// ─── UI Constants ────────────────────────────────────────────
static const int WIN_W    = 1400;
static const int WIN_H    = 900;
static const int MAP_W    = 920;
static const int PANEL_X  = 920;
static const int PANEL_W  = WIN_W - PANEL_X;
static const float CITY_R = 14.f;
static const float RIDER_R= 9.f;

// ─── Button helper struct ─────────────────────────────────────
struct Button {
    sf::RectangleShape rect;
    sf::Text           label;
    bool hovered = false;

    void setPos(float x, float y, float w, float h) {
        rect.setPosition(x, y);
        rect.setSize({w, h});
        rect.setFillColor(C::BUTTON);
        rect.setOutlineColor(C::ACCENT);
        rect.setOutlineThickness(1.f);
        label.setPosition(x + 10, y + h/2 - 9);
    }

    bool contains(sf::Vector2i pos) const {
        return rect.getGlobalBounds().contains((float)pos.x, (float)pos.y);
    }

    void draw(sf::RenderWindow& win) {
        rect.setFillColor(hovered ? C::BTN_HOV : C::BUTTON);
        win.draw(rect);
        win.draw(label);
    }
};

// ─── Main GUI class ───────────────────────────────────────────
class GUI {
    sf::RenderWindow  window;
    sf::Font          font;
    bool              fontLoaded;
    App&              app;

    // Animation clock
    sf::Clock  clock;
    float      pulse = 0.f;   // 0..1 for path animation

    // Interaction state
    int   hoveredCity  = -1;
    int   clickedFrom  = -1;  // for new-order mode

    // Buttons
    Button btnNewOrder;
    Button btnAssign;
    Button btnComplete;
    Button btnClear;
    Button btnBFS;
    Button btnDFS;

    // Scroll offset for order list
    OrderList orderList;

public:
    GUI(App& a) : window(sf::VideoMode(WIN_W, WIN_H),
                         "Route Optimizer - Pakistan Delivery Network",
                         sf::Style::Titlebar | sf::Style::Close), app(a)
    {
        window.setFramerateLimit(60);
        window.setKeyRepeatEnabled(false);
        fontLoaded = tryLoadFont();
        setupButtons();
    }

    bool fontLoadedForDisplay() const { return fontLoaded; }

    bool tryLoadFont() {
        const char* paths[] = {
            "fonts/arial.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
            "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
            "/System/Library/Fonts/Helvetica.ttc",
            "C:/Windows/Fonts/arial.ttf",
            nullptr
        };
        for (int i = 0; paths[i]; i++)
            if (std::ifstream(paths[i]) && font.loadFromFile(paths[i])) return true;
        return false;
    }

    void setupButtons() {
        float bx = PANEL_X + 14, bw = PANEL_W - 28;
        auto setBtn = [&](Button& b, float y, const char* lbl) {
            b.setPos(bx, y, bw, 36);
            if (fontLoaded) {
                b.label.setFont(font);
                b.label.setString(lbl);
                b.label.setCharacterSize(13);
                b.label.setFillColor(C::BTN_TXT);
            }
        };
        setBtn(btnNewOrder, 180, "[ N ]  New Order");
        setBtn(btnAssign,   222, "[ A ]  Auto-Assign Rider");
        setBtn(btnComplete, 264, "[ D ]  Complete Delivery");
        setBtn(btnClear,    306, "[ C ]  Clear Highlight");
        setBtn(btnBFS,      356, "[ B ]  Run BFS from Karachi");
        setBtn(btnDFS,      394, "[ F ]  Run DFS from Karachi");
    }

    // ─── MAIN RUN LOOP ────────────────────────────────────────
    void run() {
        while (window.isOpen()) {
            handleEvents();
            if (!window.isOpen()) break;
            update();
            render();
        }
    }

private:
    // ─── EVENT HANDLING ───────────────────────────────────────
    void handleEvents() {
        sf::Event ev;
        sf::Vector2i mouse = sf::Mouse::getPosition(window);

        // Update button hovers
        btnNewOrder.hovered = btnNewOrder.contains(mouse);
        btnAssign.hovered   = btnAssign.contains(mouse);
        btnComplete.hovered = btnComplete.contains(mouse);
        btnClear.hovered    = btnClear.contains(mouse);
        btnBFS.hovered      = btnBFS.contains(mouse);
        btnDFS.hovered      = btnDFS.contains(mouse);

        hoveredCity = cityAt(mouse);

        while (window.pollEvent(ev)) {
            if (ev.type == sf::Event::Closed) {
                window.close();
                return;
            }

            // ── Keyboard ──
            if (ev.type == sf::Event::KeyPressed) {
                switch (ev.key.code) {
                case sf::Keyboard::Escape:
                    if (app.mode != AppMode::NORMAL) {
                        app.mode = AppMode::NORMAL;
                        clickedFrom = -1;
                        snprintf(app.statusMsg, sizeof(app.statusMsg),
                                 "Order creation cancelled.");
                    } else { window.close(); return; }
                    break;
                case sf::Keyboard::N:
                    startNewOrder();
                    break;
                case sf::Keyboard::A:
                    doAutoAssign();
                    break;
                case sf::Keyboard::D:
                    doComplete();
                    break;
                case sf::Keyboard::C:
                    app.clearHighlight();
                    break;
                case sf::Keyboard::B:
                    app.runBFS(0);
                    break;
                case sf::Keyboard::F:
                    app.runDFS(0);
                    break;
                case sf::Keyboard::Up:
                    orderList.scroll(-1, app.orders.size());
                    break;
                case sf::Keyboard::Down:
                    orderList.scroll(1, app.orders.size());
                    break;
                default: break;
                }
            }

            // ── Mouse click ──
            if (ev.type == sf::Event::MouseButtonPressed &&
                ev.mouseButton.button == sf::Mouse::Left)
            {
                sf::Vector2i click(ev.mouseButton.x, ev.mouseButton.y);
                if (btnNewOrder.contains(click)) startNewOrder();
                else if (btnAssign.contains(click)) doAutoAssign();
                else if (btnComplete.contains(click)) doComplete();
                else if (btnClear.contains(click)) app.clearHighlight();
                else if (btnBFS.contains(click)) app.runBFS(0);
                else if (btnDFS.contains(click)) app.runDFS(0);
                else if (click.x > PANEL_X) {
                    int index = orderList.indexAt(click.x, click.y, app.orders.size());
                    if (index >= 0) app.selectOrder(app.orders[index].id);
                } else {
                    int city = cityAt(click);
                    if (city >= 0) onCityClick(city);
                }
            }

            if (ev.type == sf::Event::MouseWheelScrolled &&
                ev.mouseWheelScroll.wheel == sf::Mouse::VerticalWheel &&
                ev.mouseWheelScroll.delta != 0) {
                orderList.scroll(ev.mouseWheelScroll.delta < 0 ? 1 : -1, app.orders.size());
            }
        }
    }

    int cityAt(sf::Vector2i point) const {
        int nearest = -1;
        float best = (CITY_R + 6) * (CITY_R + 6);
        for (int i = 0; i < app.graph.numCities; ++i) {
            const City& city = app.graph.cities[i];
            float dx = city.sx - point.x, dy = city.sy - point.y;
            if (dx * dx + dy * dy < best) {
                best = dx * dx + dy * dy;
                nearest = i;
            }
        }
        return nearest;
    }

    // ─── LOGIC ACTIONS ────────────────────────────────────────
    void startNewOrder() {
        app.mode = AppMode::SELECTING_FROM;
        clickedFrom = -1;
        snprintf(app.statusMsg, sizeof(app.statusMsg),
                 "Click SOURCE city on the map...");
    }

    void onCityClick(int cityId) {
        if (app.mode == AppMode::SELECTING_FROM) {
            clickedFrom   = cityId;
            app.mode      = AppMode::SELECTING_TO;
            snprintf(app.statusMsg, sizeof(app.statusMsg),
                     "From: %s. Now click DESTINATION city...",
                     app.graph.cities[cityId].name.c_str());
        } else if (app.mode == AppMode::SELECTING_TO) {
            if (!app.addOrder(clickedFrom, cityId)) return;
            orderList.first = app.orders.size();
            orderList.scroll(0, app.orders.size());
            app.mode    = AppMode::NORMAL;
            clickedFrom = -1;
        }
    }

    void doAutoAssign() {
        // Auto-assign first pending order
        for (int i = 0; i < app.orders.size(); i++) {
            if (app.orders[i].status == OrderStatus::PENDING) {
                app.autoAssign(app.orders[i].id);
                return;
            }
        }
        // Or selected order
        if (app.selectedOrderId >= 0)
            app.autoAssign(app.selectedOrderId);
        else
            snprintf(app.statusMsg, sizeof(app.statusMsg),
                     "No pending orders to assign.");
    }

    void doComplete() {
        if (app.selectedOrderId >= 0)
            app.completeOrder(app.selectedOrderId);
        else {
            // Complete first active order
            for (int i = 0; i < app.orders.size(); i++) {
                if (app.orders[i].status == OrderStatus::ASSIGNED ||
                    app.orders[i].status == OrderStatus::IN_TRANSIT) {
                    app.completeOrder(app.orders[i].id);
                    return;
                }
            }
            snprintf(app.statusMsg, sizeof(app.statusMsg),
                     "No active orders to complete.");
        }
    }

    // ─── UPDATE ───────────────────────────────────────────────
    void update() {
        float dt = clock.restart().asSeconds();
        pulse += dt * 2.5f;
        if (pulse > 6.28f) pulse -= 6.28f;

        app.updateRiders(dt);
    }

    // ─── RENDER ───────────────────────────────────────────────
    void render() {
        window.clear(C::BG);
        drawMapBackground();
        drawRoads();
        if (app.showHighlight) drawPath();
        drawCities();
        drawRiders();
        drawPanel();
        drawStatusBar();
        window.display();
    }

    // ─── MAP BACKGROUND ───────────────────────────────────────
    void drawMapBackground() {
        sf::RectangleShape mapBg;
        mapBg.setPosition(0, 0);
        mapBg.setSize({(float)MAP_W, (float)WIN_H});
        mapBg.setFillColor(C::BG);
        window.draw(mapBg);

        // Subtle grid
        for (int x = 0; x < MAP_W; x += 60) {
            sf::Vertex line[] = {
                sf::Vertex{{(float)x, 0.f},     {20,30,45,25}},
                sf::Vertex{{(float)x, (float)WIN_H}, {20,30,45,25}}
            };
            window.draw(line, 2, sf::Lines);
        }
        for (int y = 0; y < WIN_H; y += 60) {
            sf::Vertex line[] = {
                sf::Vertex{{0.f, (float)y},     {20,30,45,25}},
                sf::Vertex{{(float)MAP_W, (float)y}, {20,30,45,25}}
            };
            window.draw(line, 2, sf::Lines);
        }

        // Map title
        if (fontLoaded) {
            sf::Text t;
            t.setFont(font);
            t.setString("PAKISTAN DELIVERY NETWORK");
            t.setCharacterSize(13);
            t.setFillColor({60, 90, 120, 180});
            t.setPosition(14, 8);
            window.draw(t);
        }
    }

    // ─── ROADS ────────────────────────────────────────────────
    void drawRoads() {
        for (int i = 0; i < app.graph.edges.size(); i++) {
            auto& e = app.graph.edges[i];
            City& ca = app.graph.cities[e.from];
            City& cb = app.graph.cities[e.to];

            // Thick road line
            drawThickLine(ca.sx, ca.sy, cb.sx, cb.sy, 2.5f, C::ROAD);

            // Distance label at midpoint
            if (fontLoaded) {
                float mx = (ca.sx + cb.sx) / 2;
                float my = (ca.sy + cb.sy) / 2;
                char buf[16];
                snprintf(buf, sizeof(buf), "%d", e.dist);
                sf::Text lbl;
                lbl.setFont(font);
                lbl.setString(buf);
                lbl.setCharacterSize(9);
                lbl.setFillColor(C::ROAD_LBL);
                lbl.setPosition(mx + 3, my - 7);
                window.draw(lbl);
            }
        }
    }

    // ─── HIGHLIGHTED PATH ─────────────────────────────────────
    void drawPath() {
        Path& p = app.highlightedPath;
        if (!p.valid || p.len < 2) return;

        float alpha = 160.f + 95.f * std::sin(pulse);
        sf::Color pathColor = C::PATH;
        pathColor.a = (sf::Uint8)alpha;

        for (int i = 0; i + 1 < p.len; i++) {
            City& ca = app.graph.cities[p.cities[i]];
            City& cb = app.graph.cities[p.cities[i+1]];
            drawThickLine(ca.sx, ca.sy, cb.sx, cb.sy, 5.f, pathColor);

            // Arrow-like dots along the path
            float mx = (ca.sx + cb.sx) / 2;
            float my = (ca.sy + cb.sy) / 2;
            sf::CircleShape dot(4.f);
            dot.setFillColor(C::PATH);
            dot.setOrigin(4.f, 4.f);
            dot.setPosition(mx, my);
            window.draw(dot);
        }

        // Label total distance
        if (fontLoaded && p.len > 0) {
            char buf[64];
            snprintf(buf, sizeof(buf), "%d km total", p.dist);
            sf::Text t;
            t.setFont(font);
            t.setString(buf);
            t.setCharacterSize(11);
            t.setFillColor(C::PATH);
            t.setPosition(14, 30);
            window.draw(t);
        }
    }

    // ─── CITY NODES ───────────────────────────────────────────
    void drawCities() {
        for (int i = 0; i < app.graph.numCities; i++) {
            City& c = app.graph.cities[i];
            bool hov = (i == hoveredCity);
            bool isSrc = (app.mode != AppMode::NORMAL && clickedFrom == i);
            bool isDst = (app.mode == AppMode::SELECTING_TO && hoveredCity == i);

            // Glow ring for hover/select
            if (hov || isSrc) {
                sf::CircleShape glow(CITY_R + 7.f);
                glow.setOrigin(CITY_R + 7.f, CITY_R + 7.f);
                glow.setPosition(c.sx, c.sy);
                sf::Color gc = isSrc ? sf::Color{0,200,100,80}
                                     : sf::Color{88,166,255,60};
                glow.setFillColor(gc);
                window.draw(glow);
            }

            // Main circle
            sf::CircleShape circle(CITY_R);
            circle.setOrigin(CITY_R, CITY_R);
            circle.setPosition(c.sx, c.sy);

            sf::Color fillColor = C::CITY;
            if (isSrc) fillColor = {50, 220, 120};
            else if (isDst) fillColor = {255, 120, 50};
            circle.setFillColor(fillColor);
            circle.setOutlineColor(C::CITY_BDR);
            circle.setOutlineThickness(1.5f);
            window.draw(circle);

            // City label
            if (fontLoaded) {
                sf::Text lbl;
                lbl.setFont(font);
                lbl.setString(c.name);
                lbl.setCharacterSize(11);
                lbl.setFillColor(hov ? C::WHITE : C::CITY_TXT);
                lbl.setPosition(c.sx + CITY_R + 4, c.sy - 8);
                window.draw(lbl);
            }
        }
    }

    // ─── RIDERS ───────────────────────────────────────────────
    void drawRiders() {
        for (LLNode<Rider>* n = app.riderList.head; n; n = n->next) {
            Rider& r = n->data;
            bool avail = (r.status == RiderStatus::AVAILABLE);
            sf::Color rColor = avail ? C::RDR_FREE : C::RDR_BUSY;

            // Outer ring
            sf::CircleShape ring(RIDER_R + 3.f);
            ring.setOrigin(RIDER_R + 3.f, RIDER_R + 3.f);
            ring.setPosition(r.screenX, r.screenY);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineColor({rColor.r, rColor.g, rColor.b, 120});
            ring.setOutlineThickness(2.f);
            window.draw(ring);

            // Inner dot
            sf::CircleShape dot(RIDER_R);
            dot.setOrigin(RIDER_R, RIDER_R);
            dot.setPosition(r.screenX, r.screenY);
            dot.setFillColor(rColor);
            window.draw(dot);

            // Rider initial
            if (fontLoaded) {
                sf::Text init;
                init.setFont(font);
                init.setString(r.name.substr(0, 1));
                init.setCharacterSize(10);
                init.setFillColor(C::WHITE);
                init.setPosition(r.screenX - 4, r.screenY - 7);
                window.draw(init);
            }
        }
    }

    // ─── RIGHT PANEL ──────────────────────────────────────────
    void drawPanel() {
        // Panel background
        sf::RectangleShape panel;
        panel.setPosition(PANEL_X, 0);
        panel.setSize({(float)PANEL_W, (float)WIN_H});
        panel.setFillColor(C::PANEL);
        window.draw(panel);

        // Separator line
        sf::RectangleShape sep;
        sep.setPosition(PANEL_X, 0);
        sep.setSize({2, (float)WIN_H});
        sep.setFillColor(C::SEP);
        window.draw(sep);

        if (!fontLoaded) return;

        float px = PANEL_X + 14;
        float py = 16;

        // ── Title ──
        drawText("ROUTE OPTIMIZER", px, py, 16, C::ACCENT, true);
        py += 24;
        drawText("Pakistan Delivery Network", px, py, 11, C::DIM);
        py += 30;

        // ── Stats bar ──
        drawSep(py); py += 14;
        char stats[128];
        snprintf(stats, sizeof(stats),
                 "Orders: %d pending  |  %d active  |  %d done",
                 app.pendingCount(), app.activeCount(), app.completedCount());
        drawText(stats, px, py, 10, C::DIM);
        py += 18;
        snprintf(stats, sizeof(stats), "Riders: %d / %d available",
                 app.availableRiders(), app.riderList.size());
        drawText(stats, px, py, 10, C::DIM);
        py += 22;

        // ── Mode indicator ──
        if (app.mode == AppMode::SELECTING_FROM) {
            sf::RectangleShape modeBar;
            modeBar.setPosition(px, py);
            modeBar.setSize({PANEL_W - 28, 24});
            modeBar.setFillColor({0, 150, 80, 60});
            window.draw(modeBar);
            drawText("Click SOURCE city on map", px + 6, py + 4, 11, {0,220,120});
        } else if (app.mode == AppMode::SELECTING_TO) {
            sf::RectangleShape modeBar;
            modeBar.setPosition(px, py);
            modeBar.setSize({PANEL_W - 28, 24});
            modeBar.setFillColor({180, 80, 0, 60});
            window.draw(modeBar);
            char buf[64];
            snprintf(buf, sizeof(buf), "From: %s — Click DESTINATION",
                     app.graph.cities[clickedFrom].name.c_str());
            drawText(buf, px + 6, py + 4, 11, {255,160,50});
        }

        py += 32; // Reserve the mode indicator even when idle.

        // ── Buttons ──
        drawSep(py); py += 8;
        drawText("ACTIONS", px, py, 10, C::DIM);
        py += 16;

        btnNewOrder.draw(window);
        btnAssign.draw(window);
        btnComplete.draw(window);
        btnClear.draw(window);
        btnBFS.draw(window);
        btnDFS.draw(window);

        // Order list
        drawSep(OrderList::top - 30);
        drawText("ORDERS", px, OrderList::top - 20, 11, C::WHITE, true);
        py = OrderList::top;
        for (int row = 0; row < OrderList::visible; ++row) {
            int index = orderList.first + row;
            if (index >= app.orders.size()) break;
            drawOrderRow(app.orders[index], OrderList::left, py);
            py += OrderList::stride;
        }
        if (app.orders.size() == 0)
            drawText("No orders yet. Press N to add one.", px, py, 10, C::DIM);
    }

    void drawOrderRow(const Order& ord, float x, float y) {
        bool selected = (ord.id == app.selectedOrderId);

        // Row background
        sf::RectangleShape row;
        row.setPosition(x, y);
        row.setSize({OrderList::right - OrderList::left, OrderList::height});
        sf::Color rowBg = selected ? sf::Color{30, 50, 80} : sf::Color{20, 28, 38};
        row.setFillColor(rowBg);
        row.setOutlineColor(selected ? C::ACCENT : C::SEP);
        row.setOutlineThickness(selected ? 1.5f : 0.5f);
        window.draw(row);

        // Status color
        sf::Color sc;
        const char* statusStr = "";
        switch (ord.status) {
        case OrderStatus::PENDING:   sc = C::ORD_PEND; statusStr = "PENDING"; break;
        case OrderStatus::ASSIGNED:  sc = C::ORD_ACTV; statusStr = "ASSIGNED"; break;
        case OrderStatus::IN_TRANSIT:sc = C::ORD_ACTV; statusStr = "TRANSIT"; break;
        case OrderStatus::COMPLETED: sc = C::ORD_DONE; statusStr = "DONE"; break;
        }

        // Color strip on left
        sf::RectangleShape strip;
        strip.setPosition(x, y);
        strip.setSize({4, OrderList::height});
        strip.setFillColor(sc);
        window.draw(strip);

        char line1[64], line2[64];
        snprintf(line1, sizeof(line1), "#%d  %s → %s",
                 ord.id,
                 app.graph.cities[ord.fromCity].name.c_str(),
                 app.graph.cities[ord.toCity].name.c_str());
        snprintf(line2, sizeof(line2), "%s  |  %d km",
                 statusStr, ord.totalDist);

        drawText(line1, x + 10, y + 5,  11, C::WHITE);
        drawText(line2, x + 10, y + 22, 10, sc);
    }

    // ─── STATUS BAR ───────────────────────────────────────────
    void drawStatusBar() {
        sf::RectangleShape bar;
        bar.setPosition(0, WIN_H - 30);
        bar.setSize({(float)WIN_W, 30});
        bar.setFillColor({10, 15, 22});
        window.draw(bar);

        sf::RectangleShape topLine;
        topLine.setPosition(0, WIN_H - 30);
        topLine.setSize({(float)WIN_W, 1});
        topLine.setFillColor(C::SEP);
        window.draw(topLine);

        if (fontLoaded && app.statusMsg[0]) {
            drawText(app.statusMsg, 14, WIN_H - 22, 11, C::ACCENT);
        }
    }

    // ─── DRAWING HELPERS ─────────────────────────────────────
    void drawText(const char* str, float x, float y,
                  unsigned sz, sf::Color col, bool bold = false)
    {
        sf::Text t;
        t.setFont(font);
        t.setString(sf::String::fromUtf8(str, str + std::strlen(str)));
        t.setCharacterSize(sz);
        t.setFillColor(col);
        if (bold) t.setStyle(sf::Text::Bold);
        t.setPosition(x, y);
        window.draw(t);
    }

    void drawText(const string& str, float x, float y,
                  unsigned sz, sf::Color col, bool bold = false)
    {
        drawText(str.c_str(), x, y, sz, col, bold);
    }

    void drawSep(float y) {
        sf::RectangleShape line;
        line.setPosition(PANEL_X + 14, y);
        line.setSize({(float)(PANEL_W - 28), 1});
        line.setFillColor(C::SEP);
        window.draw(line);
    }

    void drawThickLine(float x1, float y1, float x2, float y2,
                       float thickness, sf::Color color)
    {
        float dx = x2 - x1, dy = y2 - y1;
        float len = std::sqrt(dx*dx + dy*dy);
        if (len < 0.001f) return;

        sf::RectangleShape line({len, thickness});
        line.setOrigin(0, thickness / 2.f);
        line.setPosition(x1, y1);
        line.setRotation(std::atan2(dy, dx) * 180.f / 3.14159f);
        line.setFillColor(color);
        window.draw(line);
    }
};
