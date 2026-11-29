#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <math.h>

#define XPT2046_IRQ  36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK  25
#define XPT2046_CS   33
#define INVERT_COLORS false

SPIClass touchSPI = SPIClass(VSPI);
XPT2046_Touchscreen ts(XPT2046_CS, XPT2046_IRQ);
TFT_eSPI tft = TFT_eSPI();

int currentTab = 0;

// --- TAB 0: PURE SCIENTIFIC CALCULATOR ---
String calcExpr = "";
String calcResult = "0";
bool justEvaluated = false;

const char* calcKeys[5][6] = {
  {"7", "8", "9", "/", "sin(", "sqrt("},
  {"4", "5", "6", "*", "cos(", "^"},
  {"1", "2", "3", "-", "tan(", "("},
  {"0", ".", "pi", "+", "DEL", ")"},
  {"C", "ANS", "=", "", "", ""}
};

// --- TAB 1: DESMOS-STYLE SPLIT GRAPHING ---
String graphExpr = "x^2-4";
float graphScale = 16.0;

const char* graphKeys[6][4] = {
  {"x", "^", "(", ")"},
  {"sin(", "cos(", "sqrt(", "CLR"},
  {"7", "8", "9", "/"},
  {"4", "5", "6", "*"},
  {"1", "2", "3", "-"},
  {"0", ".", "DEL", "+"}
};

// --- TAB 2: QUADRATIC SOLVER ---
String coefStr[3] = {"1", "-3", "2"};
int activeCoef = 0;
String solverLine1 = "Press SOLVE";
String solverLine2 = "";

// =========================================================================
// MATH EXPRESSION PARSER (SUPPORTS BOTH 'CALC' AND 'GRAPH' WITH 'x')
// =========================================================================
String parseStr;
int parsePos;
bool parseErr;
double currentX = 0.0;
bool useRadians = false;

void skipSpaces() {
  while (parsePos < parseStr.length() && parseStr[parsePos] == ' ') parsePos++;
}

double parseExpression();

double parseFactor() {
  skipSpaces();
  if (parsePos >= parseStr.length()) {
    parseErr = true;
    return 0;
  }

  if (parseStr[parsePos] == '+') {
    parsePos++;
    return parseFactor();
  }
  if (parseStr[parsePos] == '-') {
    parsePos++;
    return -parseFactor();
  }

  if (parseStr[parsePos] == '(') {
    parsePos++;
    double val = parseExpression();
    skipSpaces();
    if (parsePos < parseStr.length() && parseStr[parsePos] == ')') parsePos++;
    return val;
  }

  if (isAlpha(parseStr[parsePos])) {
    String name = "";
    while (parsePos < parseStr.length() && isAlpha(parseStr[parsePos])) {
      name += parseStr[parsePos++];
    }
    if (name == "x" || name == "X") return currentX;
    if (name == "pi") return PI;

    skipSpaces();
    if (parsePos < parseStr.length() && parseStr[parsePos] == '(') {
      parsePos++;
      double arg = parseExpression();
      skipSpaces();
      if (parsePos < parseStr.length() && parseStr[parsePos] == ')') parsePos++;

      double angle = useRadians ? arg : (arg * PI / 180.0);
      if (name == "sin") return sin(angle);
      if (name == "cos") return cos(angle);
      if (name == "tan") return tan(angle);

      if (name == "sqrt") {
        if (arg < 0) {
          parseErr = true;
          return 0;
        }
        return sqrt(arg);
      }
    }
    parseErr = true;
    return 0;
  }

  int start = parsePos;
  while (parsePos < parseStr.length() && (isDigit(parseStr[parsePos]) || parseStr[parsePos] == '.')) {
    parsePos++;
  }
  if (start == parsePos) {
    parseErr = true;
    return 0;
  }
  double num = parseStr.substring(start, parsePos).toDouble();

  // Implicit multiplication: e.g., 2x, 2sin(x), 2(x+1)
  skipSpaces();
  if (parsePos < parseStr.length() && (isAlpha(parseStr[parsePos]) || parseStr[parsePos] == '(')) {
    num *= parseFactor();
  }
  return num;
}

double parsePower() {
  double base = parseFactor();
  skipSpaces();
  if (parsePos < parseStr.length() && parseStr[parsePos] == '^') {
    parsePos++;
    return pow(base, parsePower());
  }
  return base;
}

double parseTerm() {
  double val = parsePower();
  while (true) {
    skipSpaces();
    if (parsePos >= parseStr.length()) break;
    char op = parseStr[parsePos];
    if (op == '*' || op == '/') {
      parsePos++;
      double right = parsePower();
      if (op == '*') val *= right;
      else {
        if (right == 0) {
          parseErr = true;
          return 0;
        }
        val /= right;
      }
    } else break;
  }
  return val;
}

double parseExpression() {
  double val = parseTerm();
  while (true) {
    skipSpaces();
    if (parsePos >= parseStr.length()) break;
    char op = parseStr[parsePos];
    if (op == '+' || op == '-') {
      parsePos++;
      double right = parseTerm();
      if (op == '+') val += right;
      else val -= right;
    } else break;
  }
  return val;
}

double evaluateFormula(String formula, double xVal, bool &ok) {
  parseStr = formula;
  parsePos = 0;
  parseErr = false;
  currentX = xVal;
  useRadians = (currentTab == 1);
  double res = parseExpression();
  ok = (!parseErr && !isnan(res) && !isinf(res));
  return res;
}

String formatNum(double val) {
  if (fabs(val) < 1e-9) val = 0;
  String s = String(val, 6);
  while (s.endsWith("0") && s.indexOf('.') != -1) s.remove(s.length() - 1);
  if (s.endsWith(".")) s.remove(s.length() - 1);
  return s;
}
// =========================================================================
// TOP NAVIGATION BAR
// =========================================================================
void drawTopTabs() {
  const char* names[3] = {"CALC", "GRAPH", "SOLVER"};
  int tabW = 104;
  for (int i = 0; i < 3; i++) {
    int x = 2 + i * (tabW + 2);
    uint16_t bg = (currentTab == i) ? TFT_CYAN : TFT_DARKGREY;
    uint16_t fg = (currentTab == i) ? TFT_BLACK : TFT_WHITE;
    tft.fillRoundRect(x, 2, tabW, 24, 4, bg);
    tft.setTextColor(fg, bg);
    tft.setTextSize(2);
    int tx = x + (tabW - strlen(names[i]) * 12) / 2;
    tft.setCursor(tx, 6);
    tft.print(names[i]);
  }
}

// =========================================================================
// SCREEN 0: STANDALONE SCIENTIFIC CALCULATOR
// =========================================================================
void updateCalcDisplay() {
  tft.fillRect(4, 30, 312, 44, TFT_NAVY);
  tft.drawRect(4, 30, 312, 44, TFT_CYAN);

  tft.setTextColor(TFT_YELLOW, TFT_NAVY);
  tft.setTextSize(1);
  tft.setCursor(10, 35);
  String disp = calcExpr;
  if (disp.length() > 48) disp = disp.substring(disp.length() - 48);
  tft.print(disp);

  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  tft.setTextSize(2);
  int w = calcResult.length() * 12;
  int x = 310 - w;
  if (x < 10) x = 10;
  tft.setCursor(x, 52);
  tft.print(calcResult);
}

void drawCalcScreen() {
  tft.fillRect(0, 28, 320, 212, TFT_BLACK);
  updateCalcDisplay();

  int startY = 78, btnW = 49, btnH = 29, gap = 3;
  for (int r = 0; r < 5; r++) {
    for (int c = 0; c < 6; c++) {
      if (r == 4 && c > 2) continue;
      int x = (r == 4) ? (4 + c * 105) : (4 + c * (btnW + gap));
      int y = startY + r * (btnH + gap);
      int w = (r == 4) ? 101 : btnW;

      String lbl = calcKeys[r][c];
      uint16_t bg = 0x2104;
      if (lbl == "C" || lbl == "DEL") bg = TFT_MAROON;
      else if (lbl == "=") bg = TFT_DARKGREEN;
      else if (c >= 3 || lbl == "ANS") bg = TFT_BLUE;

      tft.fillRoundRect(x, y, w, btnH, 4, bg);
      tft.drawRoundRect(x, y, w, btnH, 4, TFT_DARKCYAN);

      tft.setTextColor(TFT_WHITE, bg);
      tft.setTextSize(lbl.length() >= 4 ? 1 : 2);
      int charW = (lbl.length() >= 4) ? 6 : 12;
      int charH = (lbl.length() >= 4) ? 8 : 16;
      tft.setCursor(x + (w - lbl.length() * charW) / 2, y + (btnH - charH) / 2);
      tft.print(lbl);
    }
  }
}

void handleCalcKey(String k) {
  if (k == "C") {
    calcExpr = ""; calcResult = "0"; justEvaluated = false;
  } else if (k == "DEL") {
    if (calcExpr.length() > 0) calcExpr.remove(calcExpr.length() - 1);
    justEvaluated = false;
  } else if (k == "ANS") {
    if (justEvaluated) {
      calcExpr = calcResult;
      justEvaluated = false;
    }
    else calcExpr += calcResult;
  } else if (k == "=") {
    if (calcExpr.length() == 0) return;
    bool ok = false;
    double res = evaluateFormula(calcExpr, 0.0, ok);
    calcResult = ok ? formatNum(res) : "Syntax / Math Err";
    justEvaluated = true;
  } else {
    if (justEvaluated) {
      if (k == "+" || k == "-" || k == "*" || k == "/" || k == "^") calcExpr = calcResult + k;
      else calcExpr = k;
      justEvaluated = false;
    } else {
      calcExpr += k;
    }
  }
  updateCalcDisplay();
}

// =========================================================================
// SCREEN 1: DESMOS-STYLE SPLIT GRAPHING (LEFT: AXES, RIGHT: FUNCTION KEYPAD)
// =========================================================================
void updateGraphViewport() {
  // Left pane: x=[4..166] (w=162), y=[30..236] (h=206) -> Center (85, 133)
  int gx0 = 4, gy0 = 30, gw = 162, gh = 206;
  int cx = gx0 + gw / 2; // 85
  int cy = gy0 + gh / 2; // 133

  tft.fillRect(gx0, gy0, gw, gh, TFT_BLACK);
  tft.drawRect(gx0, gy0, gw, gh, TFT_DARKGREY);

  // Coordinate grid
  for (int x = cx; x < gx0 + gw - 1; x += (int)graphScale) tft.drawFastVLine(x, gy0 + 1, gh - 2, 0x18E3);
  for (int x = cx; x > gx0 + 1; x -= (int)graphScale) tft.drawFastVLine(x, gy0 + 1, gh - 2, 0x18E3);
  for (int y = cy; y < gy0 + gh - 1; y += (int)graphScale) tft.drawFastHLine(gx0 + 1, y, gw - 2, 0x18E3);
  for (int y = cy; y > gy0 + 1; y -= (int)graphScale) tft.drawFastHLine(gx0 + 1, y, gw - 2, 0x18E3);

  // X and Y axes
  tft.drawFastHLine(gx0 + 1, cy, gw - 2, TFT_WHITE);
  tft.drawFastVLine(cx, gy0 + 1, gh - 2, TFT_WHITE);
  tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  tft.setTextSize(1);
  tft.setCursor(gx0 + gw - 9, cy + 3); tft.print("x");
  tft.setCursor(cx + 4, gy0 + 3);      tft.print("y");

  // Plot curve live
  if (graphExpr.length() > 0) {
    int prevPx = -1, prevPy = -1;
    for (int px = gx0 + 2; px <= gx0 + gw - 3; px++) {
      double x = (px - cx) / graphScale;
      bool ok = false;
      double y = evaluateFormula(graphExpr, x, ok);
      if (!ok) {
        prevPx = -1;
        continue;
      }
      int py = cy - (int)(y * graphScale);
      if (py >= gy0 + 2 && py <= gy0 + gh - 3) {
        if (prevPx != -1 && abs(py - prevPy) < 80) {
          tft.drawLine(prevPx, prevPy, px, py, TFT_GREEN);
        } else {
          tft.drawPixel(px, py, TFT_GREEN);
        }
        prevPx = px;
        prevPy = py;
      } else {
        prevPx = -1;
      }
    }
  }

  // Zoom [-] and [+] buttons in bottom corners of graph box
  tft.fillRoundRect(gx0 + 4, gy0 + gh - 22, 24, 18, 3, TFT_NAVY);
  tft.drawRoundRect(gx0 + 4, gy0 + gh - 22, 24, 18, 3, TFT_CYAN);
  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  tft.setCursor(gx0 + 13, gy0 + gh - 17); tft.print("-");

  tft.fillRoundRect(gx0 + gw - 28, gy0 + gh - 22, 24, 18, 3, TFT_NAVY);
  tft.drawRoundRect(gx0 + gw - 28, gy0 + gh - 22, 24, 18, 3, TFT_CYAN);
  tft.setCursor(gx0 + gw - 19, gy0 + gh - 17); tft.print("+");

  // Right pane formula bar: x=[170..316] (w=146), y=[30..54]
  tft.fillRect(170, 30, 146, 24, TFT_NAVY);
  tft.drawRect(170, 30, 146, 24, TFT_CYAN);
  tft.setTextColor(TFT_YELLOW, TFT_NAVY);
  tft.setTextSize(1);
  tft.setCursor(174, 38);
  String fDisp = "y=" + graphExpr;
  if (fDisp.length() > 22) fDisp = "y=.." + graphExpr.substring(graphExpr.length() - 18);
  tft.print(fDisp);
}

void drawGraphScreen() {
  tft.fillRect(0, 28, 320, 212, TFT_BLACK);
  updateGraphViewport();

  // Right pane dedicated 6x4 function keypad: x=[170..316], y=[58..236]
  int kx0 = 170, ky0 = 58, kw = 34, kh = 27, gap = 3;
  for (int r = 0; r < 6; r++) {
    for (int c = 0; c < 4; c++) {
      int x = kx0 + c * (kw + gap);
      int y = ky0 + r * (kh + gap);
      String lbl = graphKeys[r][c];

      uint16_t bg = 0x2104;
      if (lbl == "CLR" || lbl == "DEL") bg = TFT_MAROON;
      else if (lbl == "x") bg = TFT_PURPLE;
      else if (r <= 1 || c == 3) bg = TFT_BLUE;

      tft.fillRoundRect(x, y, kw, kh, 3, bg);
      tft.drawRoundRect(x, y, kw, kh, 3, TFT_DARKCYAN);
      tft.setTextColor(TFT_WHITE, bg);
      tft.setTextSize(1);
      tft.setCursor(x + (kw - lbl.length() * 6) / 2, y + (kh - 8) / 2);
      tft.print(lbl);
    }
  }
}

void handleGraphTouch(int sx, int sy) {
  // 1. Check Zoom [-] and [+] inside graph viewport
  if (sy >= 210 && sy <= 236) {
    if (sx >= 6 && sx <= 34 && graphScale > 6) {
      graphScale -= 3;
      updateGraphViewport();
      return;
    }
    if (sx >= 136 && sx <= 166 && graphScale < 46) {
      graphScale += 3;
      updateGraphViewport();
      return;
    }
  }

  // 2. Check Right-side Function Keypad
  int kx0 = 170, ky0 = 58, kw = 34, kh = 27, gap = 3;
  for (int r = 0; r < 6; r++) {
    for (int c = 0; c < 4; c++) {
      int x = kx0 + c * (kw + gap);
      int y = ky0 + r * (kh + gap);
      if (sx >= x && sx <= x + kw && sy >= y && sy <= y + kh) {
        String k = graphKeys[r][c];
        if (k == "CLR") graphExpr = "";
        else if (k == "DEL") {
          if (graphExpr.length() > 0) graphExpr.remove(graphExpr.length() - 1);
        } else if (graphExpr.length() < 26) {
          graphExpr += k;
        }
        updateGraphViewport(); // Live redraw like Desmos!
        return;
      }
    }
  }
}

// =========================================================================
// SCREEN 2: QUADRATIC EQUATION SOLVER
// =========================================================================
void solveQuadratic() {
  double a = coefStr[0].toDouble();
  double b = coefStr[1].toDouble();
  double c = coefStr[2].toDouble();

  if (a == 0) {
    if (b == 0) {
      solverLine1 = "Not an equation";
      solverLine2 = "";
    }
    else {
      solverLine1 = "Linear root:";
      solverLine2 = "x = " + formatNum(-c / b);
    }
    return;
  }

  double D = b * b - 4.0 * a * c;
  solverLine1 = "D = " + formatNum(D);
  if (D > 0) {
    double x1 = (-b + sqrt(D)) / (2.0 * a);
    double x2 = (-b - sqrt(D)) / (2.0 * a);
    solverLine2 = "x1=" + formatNum(x1) + "  x2=" + formatNum(x2);
  } else if (D == 0) {
    solverLine2 = "x = " + formatNum(-b / (2.0 * a));
  } else {
    solverLine2 = "No real roots (D < 0)";
  }
}

void drawSolverScreen() {
  tft.fillRect(0, 28, 320, 212, TFT_BLACK);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(28, 34);
  tft.print("a*x^2 + b*x + c = 0");

  const char* cNames[3] = {"a=", "b=", "c="};
  for (int i = 0; i < 3; i++) {
    int bx = 8 + i * 103;
    uint16_t bg = (activeCoef == i) ? TFT_BLUE : TFT_DARKGREY;
    tft.fillRoundRect(bx, 58, 98, 30, 4, bg);
    tft.drawRoundRect(bx, 58, 98, 30, 4, TFT_WHITE);
    tft.setTextColor(TFT_WHITE, bg);
    tft.setTextSize(2);
    tft.setCursor(bx + 6, 65);
    tft.print(cNames[i]);
    tft.print(coefStr[i]);
  }

  tft.fillRect(8, 94, 304, 44, TFT_NAVY);
  tft.drawRect(8, 94, 304, 44, TFT_GREEN);
  tft.setTextColor(TFT_YELLOW, TFT_NAVY);
  tft.setTextSize(2);
  tft.setCursor(16, 99);
  tft.print(solverLine1);
  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  tft.setCursor(16, 119);
  tft.print(solverLine2);

  const char* sKeys[2][7] = {
    {"1", "2", "3", "4", "5", "+/-", "CLR"},
    {"6", "7", "8", "9", "0", ".", "SOLVE"}
  };
  for (int r = 0; r < 2; r++) {
    for (int c = 0; c < 7; c++) {
      int kx = 6 + c * 44;
      int ky = 146 + r * 44;
      String lbl = sKeys[r][c];
      uint16_t bg = 0x2104;
      if (lbl == "SOLVE") bg = TFT_DARKGREEN;
      else if (lbl == "CLR") bg = TFT_MAROON;
      tft.fillRoundRect(kx, ky, 41, 38, 4, bg);
      tft.drawRoundRect(kx, ky, 41, 38, 4, TFT_CYAN);
      tft.setTextColor(TFT_WHITE, bg);
      tft.setTextSize(lbl.length() >= 3 ? 1 : 2);
      int cw = (lbl.length() >= 3) ? 6 : 12;
      tft.setCursor(kx + (41 - lbl.length() * cw) / 2, ky + 13);
      tft.print(lbl);
    }
  }
}
void handleSolverTouch(int sx, int sy) {
  if (sy >= 58 && sy <= 88) {
    for (int i = 0; i < 3; i++) {
      int bx = 8 + i * 103;
      if (sx >= bx && sx <= bx + 98) {
        activeCoef = i;
        drawSolverScreen();
        return;
      }
    }
  }
  const char* sKeys[2][7] = {
    {"1", "2", "3", "4", "5", "+/-", "CLR"},
    {"6", "7", "8", "9", "0", ".", "SOLVE"}
  };
  for (int r = 0; r < 2; r++) {
    for (int c = 0; c < 7; c++) {
      int kx = 6 + c * 44;
      int ky = 146 + r * 44;
      if (sx >= kx && sx <= kx + 41 && sy >= ky && sy <= ky + 38) {
        String k = sKeys[r][c];
        if (k == "CLR") coefStr[activeCoef] = "0";
        else if (k == "+/-") {
          if (coefStr[activeCoef].startsWith("-")) coefStr[activeCoef].remove(0, 1);
          else if (coefStr[activeCoef] != "0") coefStr[activeCoef] = "-" + coefStr[activeCoef];
        } else if (k == "SOLVE") {
          solveQuadratic();
        } else {
          if (coefStr[activeCoef] == "0" && k != ".") coefStr[activeCoef] = k;
          else if (coefStr[activeCoef].length() < 6) coefStr[activeCoef] += k;
        }
        drawSolverScreen();
        return;
      }
    }
  }
}
// =========================================================================
// MAIN SETUP & TOUCH DISPATCHER
// =========================================================================
void renderActiveScreen() {
  drawTopTabs();
  if (currentTab == 0) drawCalcScreen();
  else if (currentTab == 1) drawGraphScreen();
  else drawSolverScreen();
}
void setup() {
  Serial.begin(115200);
  pinMode(21, OUTPUT);
  digitalWrite(21, HIGH);
  tft.init();
  tft.setRotation(1);
  tft.invertDisplay(INVERT_COLORS);
  tft.fillScreen(TFT_BLACK);
  touchSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  ts.begin(touchSPI);
  ts.setRotation(1);
  renderActiveScreen();
}
void loop() {
  if (ts.tirqTouched() && ts.touched()) {
    TS_Point p = ts.getPoint();
    int sx = map(p.x, 200, 3700, 0, 320);
    int sy = map(p.y, 240, 3800, 0, 240);
    if (sy >= 0 && sy <= 28) {
      int newTab = sx / 107;
      if (newTab >= 0 && newTab <= 2 && newTab != currentTab) {
        currentTab = newTab;
        renderActiveScreen();
        delay(220);
        return;
      }
    }
    if (currentTab == 0) {
      int startY = 78, btnW = 49, btnH = 29, gap = 3;
      for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 6; c++) {
          if (r == 4 && c > 2) continue;
          int x = (r == 4) ? (4 + c * 105) : (4 + c * (btnW + gap));
          int y = startY + r * (btnH + gap);
          int w = (r == 4) ? 101 : btnW;
          if (sx >= x && sx <= x + w && sy >= y && sy <= y + btnH) {
            handleCalcKey(calcKeys[r][c]);
            delay(180);
            return;
          }
        }
      }
    } else if (currentTab == 1) {
      handleGraphTouch(sx, sy);
      delay(180);
    } else if (currentTab == 2) {
      handleSolverTouch(sx, sy);
      delay(180);
    }
  }
}
