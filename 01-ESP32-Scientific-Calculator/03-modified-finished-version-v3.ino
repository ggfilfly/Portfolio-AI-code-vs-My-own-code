#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <math.h>

// Dedicated VSPI pins for the XPT2046 resistive touch controller on ESP32-2432S028R
#define XPT2046_IRQ  36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK  25
#define XPT2046_CS   33

#define INVERT_COLORS false

SPIClass touchSPI = SPIClass(VSPI);
XPT2046_Touchscreen ts(XPT2046_CS, XPT2046_IRQ);
TFT_eSPI tft = TFT_eSPI();

// Active tab index: 0 = CALC, 1 = GRAPH, 2 = SOLVE, 3 = BASE
int currentTab = 0;

// =========================================================================
// TAB 0: SCIENTIFIC CALCULATOR STATE
// =========================================================================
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

// =========================================================================
// TAB 1: DESMOS-STYLE GRAPHING STATE
// =========================================================================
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

// =========================================================================
// TAB 2: UNIVERSAL EQUATION SOLVER STATE
// =========================================================================
String eqExpr = "2^x=32";
String eqResLine1 = "Press SOLVE";
String eqResLine2 = "";

const char* eqKeys[4][6] = {
  {"7", "8", "9", "/", "x", "^"},
  {"4", "5", "6", "*", "(", ")"},
  {"1", "2", "3", "-", "sin(", "sqrt("},
  {"0", ".", "=", "+", "DEL", "SOLVE"}
};

// =========================================================================
// TAB 3: NUMBER BASE CONVERTER STATE
// =========================================================================
String baseInput = "255";
int srcBase = 10; // Supported input bases: 2, 8, 10, 16

// =========================================================================
// RECURSIVE-DESCENT MATHEMATICAL EXPRESSION PARSER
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

  // Unary plus and minus
  if (parseStr[parsePos] == '+') {
    parsePos++;
    return parseFactor();
  }
  if (parseStr[parsePos] == '-') {
    parsePos++;
    return -parseFactor();
  }

  // Parenthesized sub-expressions
  if (parseStr[parsePos] == '(') {
    parsePos++;
    double val = parseExpression();
    skipSpaces();
    if (parsePos < parseStr.length() && parseStr[parsePos] == ')') parsePos++;
    return val;
  }

  // Variables, mathematical constants, and functions
  if (isAlpha(parseStr[parsePos])) {
    String name = "";
    while (parsePos < parseStr.length() && isAlpha(parseStr[parsePos])) {
      name += parseStr[parsePos++];
    }
    if (name == "x" || name == "X") return currentX;
    if (name == "pi") return PI;
    if (name == "e") return EULER;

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
      if (name == "ln") {
        if (arg <= 0) {
          parseErr = true;
          return 0;
        }
        return log(arg);
      }
    }
    parseErr = true;
    return 0;
  }

  // Numeric literals
  int start = parsePos;
  while (parsePos < parseStr.length() && (isDigit(parseStr[parsePos]) || parseStr[parsePos] == '.')) {
    parsePos++;
  }
  if (start == parsePos) {
    parseErr = true;
    return 0;
  }
  double num = parseStr.substring(start, parsePos).toDouble();

  // Implicit multiplication (e.g., 2x, 2(x+1), 2sin(x))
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
    return pow(base, parsePower()); // Right-associative exponentiation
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

double evaluateFormula(String formula, double xVal, bool radMode, bool & ok) {
  parseStr = formula;
  parsePos = 0;
  parseErr = false;
  currentX = xVal;
  useRadians = radMode;
  double res = parseExpression();
  ok = (!parseErr && !isnan(res) && !isinf(res));
  return res;
}

String formatNum(double val) {
  if (fabs(val) < 1e-7) val = 0;
  String s = String(val, 5);
  while (s.endsWith("0") && s.indexOf('.') != -1) s.remove(s.length() - 1);
  if (s.endsWith(".")) s.remove(s.length() - 1);
  return s;
}

// =========================================================================
// TOP 4-TAB NAVIGATION BAR
// =========================================================================
void drawTopTabs() {
  const char* names[4] = {"CALC", "GRAPH", "SOLVE", "BASE"};
  int tabW = 78;
  for (int i = 0; i < 4; i++) {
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
// SCREEN 0: SCIENTIFIC CALCULATOR (DEGREE MODE)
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
    double res = evaluateFormula(calcExpr, 0.0, false, ok);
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
// SCREEN 1: DESMOS-STYLE SPLIT GRAPHING (RADIANS + AXIS INTERCEPTS)
// =========================================================================
void updateGraphViewport() {
  int gx0 = 4, gy0 = 30, gw = 162, gh = 206;
  int cx = gx0 + gw / 2;
  int cy = gy0 + gh / 2;

  tft.fillRect(gx0, gy0, gw, gh, TFT_BLACK);
  tft.drawRect(gx0, gy0, gw, gh, TFT_DARKGREY);

  // High-contrast coordinate grid lines
  int step = (int)graphScale;
  for (int x = cx + step; x < gx0 + gw - 1; x += step) tft.drawFastVLine(x, gy0 + 1, gh - 2, 0x39E7);
  for (int x = cx - step; x > gx0 + 1; x -= step)      tft.drawFastVLine(x, gy0 + 1, gh - 2, 0x39E7);
  for (int y = cy + step; y < gy0 + gh - 1; y += step) tft.drawFastHLine(gx0 + 1, y, gw - 2, 0x39E7);
  for (int y = cy - step; y > gy0 + 1; y -= step)      tft.drawFastHLine(gx0 + 1, y, gw - 2, 0x39E7);

  // Primary X and Y axes with unit tick marks
  tft.drawFastHLine(gx0 + 1, cy, gw - 2, TFT_WHITE);
  tft.drawFastVLine(cx, gy0 + 1, gh - 2, TFT_WHITE);
  tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  tft.setTextSize(1);
  tft.setCursor(gx0 + gw - 9, cy + 3); tft.print("x");
  tft.setCursor(cx + 4, gy0 + 3);      tft.print("y");
  tft.setCursor(cx + 2, cy + 2);       tft.print("0");
  if (cx + step < gx0 + gw - 12) {
    tft.drawFastVLine(cx + step, cy - 2, 5, TFT_WHITE);
    tft.setCursor(cx + step - 2, cy + 4); tft.print("1");
  }
  if (cy - step > gy0 + 10) {
    tft.drawFastHLine(cx - 2, cy - step, 5, TFT_WHITE);
    tft.setCursor(cx + 4, cy - step - 3); tft.print("1");
  }

  String yIntStr = "Y:-";
  String xIntStr = "X:-";

  if (graphExpr.length() > 0) {
    int prevPx = -1, prevPy = -1;
    double prevX = 0, prevY = 0;
    bool prevOk = false;
    double xRoots[3];
    int rootCnt = 0;

    // Plot curve pixel-by-pixel and detect X-axis zero crossings
    for (int px = gx0 + 2; px <= gx0 + gw - 3; px++) {
      double x = (px - cx) / graphScale;
      bool ok = false;
      double y = evaluateFormula(graphExpr, x, true, ok);

      if (ok && prevOk) {
        if (fabs(y) < 1e-4 || (prevY < 0 && y > 0) || (prevY > 0 && y < 0)) {
          double rx = (fabs(y - prevY) > 1e-9) ? (prevX - prevY * (x - prevX) / (y - prevY)) : x;
          if (fabs(rx) < 0.05) rx = 0.0;
          if (rootCnt == 0 || fabs(rx - xRoots[rootCnt - 1]) > 0.15) {
            if (rootCnt < 3) xRoots[rootCnt++] = rx;
          }
        }
      }

      if (!ok) {
        prevPx = -1;
        prevOk = false;
        continue;
      }
      int py = cy - (int)(y * graphScale);
      if (py >= gy0 + 2 && py <= gy0 + gh - 3) {
        if (prevPx != -1 && abs(py - prevPy) < 80) tft.drawLine(prevPx, prevPy, px, py, TFT_GREEN);
        else tft.drawPixel(px, py, TFT_GREEN);
        prevPx = px; prevPy = py;
      } else {
        prevPx = -1;
      }
      prevX = x; prevY = y; prevOk = ok;
    }

    // Compute and highlight Y-intercept (x = 0) in yellow
    bool okY = false;
    double y0 = evaluateFormula(graphExpr, 0.0, true, okY);
    if (okY) {
      if (fabs(y0) < 0.01) y0 = 0.0;
      yIntStr = "Y:(0;" + formatNum(y0) + ")";
      int py0 = cy - (int)(y0 * graphScale);
      if (py0 >= gy0 + 3 && py0 <= gy0 + gh - 26) {
        tft.fillCircle(cx, py0, 3, TFT_YELLOW);
      }
    }

    // Highlight X-intercepts (roots) in red and format coordinates
    if (rootCnt > 0) {
      xIntStr = "X:";
      for (int i = 0; i < rootCnt; i++) {
        if (i > 0) xIntStr += ",";
        xIntStr += formatNum(xRoots[i]);
        int rpx = cx + (int)(xRoots[i] * graphScale);
        if (rpx >= gx0 + 3 && rpx <= gx0 + gw - 3) {
          tft.fillCircle(rpx, cy, 3, TFT_RED);
        }
      }
    }
  }

  // Bottom intercept readout bar between zoom buttons
  tft.fillRect(gx0 + 30, gy0 + gh - 23, gw - 60, 20, 0x000F);
  tft.setTextSize(1);
  tft.setTextColor(TFT_YELLOW, 0x000F);
  tft.setCursor(gx0 + 32, gy0 + gh - 21);
  tft.print(yIntStr);
  tft.setTextColor(TFT_CYAN, 0x000F);
  tft.setCursor(gx0 + 32, gy0 + gh - 12);
  tft.print(xIntStr);

  // Zoom '-' and '+' buttons
  tft.fillRoundRect(gx0 + 4, gy0 + gh - 22, 24, 18, 3, TFT_NAVY);
  tft.drawRoundRect(gx0 + 4, gy0 + gh - 22, 24, 18, 3, TFT_CYAN);
  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  tft.setCursor(gx0 + 13, gy0 + gh - 17); tft.print("-");

  tft.fillRoundRect(gx0 + gw - 28, gy0 + gh - 22, 24, 18, 3, TFT_NAVY);
  tft.drawRoundRect(gx0 + gw - 28, gy0 + gh - 22, 24, 18, 3, TFT_CYAN);
  tft.setCursor(gx0 + gw - 19, gy0 + gh - 17); tft.print("+");

  // Active formula display box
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
        }
        else if (graphExpr.length() < 26) graphExpr += k;
        updateGraphViewport();
        return;
      }
    }
  }
}

// =========================================================================
// SCREEN 2: UNIVERSAL EQUATION SOLVER (LINEAR, QUADRATIC, EXPONENTIAL, ETC.)
// =========================================================================
double evalDiff(String lhs, String rhs, double x, bool & ok) {
  bool ok1 = false, ok2 = false;
  double v1 = evaluateFormula(lhs, x, false, ok1);
  double v2 = evaluateFormula(rhs, x, false, ok2);
  ok = (ok1 && ok2);
  return v1 - v2;
}

double refineRoot(String lhs, String rhs, double a, double b) {
  bool ok;
  double fa = evalDiff(lhs, rhs, a, ok);
  for (int i = 0; i < 45; i++) {
    double m = 0.5 * (a + b);
    double fm = evalDiff(lhs, rhs, m, ok);
    if (!ok) return m;
    if (fabs(fm) < 1e-9) return m;
    if ((fa < 0 && fm > 0) || (fa > 0 && fm < 0)) {
      b = m;
    }
    else {
      a = m;
      fa = fm;
    }
  }
  return 0.5 * (a + b);
}

void solveGeneralEquation() {
  int eqPos = eqExpr.indexOf('=');
  if (eqPos == -1) {
    eqResLine1 = "Add '=' sign in equation!";
    eqResLine2 = "Example: 2^x=32";
    return;
  }
  String lhs = eqExpr.substring(0, eqPos);
  String rhs = eqExpr.substring(eqPos + 1);
  if (lhs.length() == 0 || rhs.length() == 0) {
    eqResLine1 = "Incomplete equation";
    eqResLine2 = "";
    return;
  }
  double roots[4];
  int found = 0;
  double prevX = -50.0;
  bool prevOk = false;
  double prevF = evalDiff(lhs, rhs, prevX, prevOk);

  // Coarse scan across [-50, 50] with bisection root refinement
  for (double x = -49.75; x <= 50.0; x += 0.25) {
    bool ok = false;
    double f = evalDiff(lhs, rhs, x, ok);
    if (ok && fabs(f) < 1e-6) {
      if (found == 0 || fabs(x - roots[found - 1]) > 1e-3) {
        if (found < 4) roots[found++] = x;
      }
    } else if (prevOk && ok && ((prevF < 0 && f > 0) || (prevF > 0 && f < 0))) {
      double r = refineRoot(lhs, rhs, prevX, x);
      bool checkOk = false;
      if (fabs(evalDiff(lhs, rhs, r, checkOk)) < 1e-3) {
        if (found == 0 || fabs(r - roots[found - 1]) > 1e-3) {
          if (found < 4) roots[found++] = r;
        }
      }
    }
    prevX = x;
    prevF = f;
    prevOk = ok;
  }

  if (found == 0) {
    eqResLine1 = "No real roots in [-50, 50]";
    eqResLine2 = "Check syntax or domain";
  } else {
    eqResLine1 = "Found " + String(found) + " root(s):";
    eqResLine2 = "";
    for (int i = 0; i < found; i++) {
      if (i > 0) eqResLine2 += "  ";
      eqResLine2 += "x" + String(i + 1) + "=" + formatNum(roots[i]);
    }
  }
}

void updateSolverDisplay() {
  tft.fillRect(4, 30, 312, 66, TFT_NAVY);
  tft.drawRect(4, 30, 312, 66, TFT_GREEN);

  tft.setTextColor(TFT_YELLOW, TFT_NAVY);
  tft.setTextSize(2);
  tft.setCursor(10, 35);
  String disp = eqExpr;
  if (disp.length() > 24) disp = disp.substring(disp.length() - 24);
  tft.print(disp);

  tft.setTextColor(TFT_CYAN, TFT_NAVY);
  tft.setTextSize(1);
  tft.setCursor(10, 60);
  tft.print(eqResLine1);

  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  tft.setTextSize(2);
  tft.setCursor(10, 74);
  tft.print(eqResLine2);
}

void drawSolverScreen() {
  tft.fillRect(0, 28, 320, 212, TFT_BLACK);
  updateSolverDisplay();

  int kx0 = 4, ky0 = 102, kw = 49, kh = 31, gap = 3;
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 6; c++) {
      int x = kx0 + c * (kw + gap);
      int y = ky0 + r * (kh + gap);
      String lbl = eqKeys[r][c];

      uint16_t bg = 0x2104;
      if (lbl == "SOLVE") bg = TFT_DARKGREEN;
      else if (lbl == "DEL") bg = TFT_MAROON;
      else if (lbl == "x") bg = TFT_PURPLE;
      else if (c >= 3) bg = TFT_BLUE;
      tft.fillRoundRect(x, y, kw, kh, 4, bg);
      tft.drawRoundRect(x, y, kw, kh, 4, TFT_DARKCYAN);
      tft.setTextColor(TFT_WHITE, bg);
      tft.setTextSize(lbl.length() >= 4 ? 1 : 2);
      int cw = (lbl.length() >= 4) ? 6 : 12;
      int ch = (lbl.length() >= 4) ? 8 : 16;
      tft.setCursor(x + (kw - lbl.length() * cw) / 2, y + (kh - ch) / 2);
      tft.print(lbl);
    }
  }
}
void handleSolverTouch(int sx, int sy) {
  if (sy >= 30 && sy <= 96) {
    eqExpr = "";
    eqResLine1 = "Enter equation (e.g. x^2=9)";
    eqResLine2 = "";
    updateSolverDisplay();
    return;
  }
  int kx0 = 4, ky0 = 102, kw = 49, kh = 31, gap = 3;
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 6; c++) {
      int x = kx0 + c * (kw + gap);
      int y = ky0 + r * (kh + gap);
      if (sx >= x && sx <= x + kw && sy >= y && sy <= y + kh) {
        String k = eqKeys[r][c];
        if (k == "DEL") {
          if (eqExpr.length() > 0) eqExpr.remove(eqExpr.length() - 1);
        } else if (k == "SOLVE") {
          solveGeneralEquation();
        } else if (eqExpr.length() < 28) {
          eqExpr += k;
        }
        updateSolverDisplay();
        return;
      }
    }
  }
}
// =========================================================================
// SCREEN 3: NUMBER SYSTEM CONVERTER (BIN / OCT / DEC / HEX)
// =========================================================================
String toBaseStr(uint64_t num, int base) {
  if (num == 0) return "0";
  const char* digits = "0123456789ABCDEF";
  String res = "";
  while (num > 0) {
    res = String(digits[num % base]) + res;
    num /= base;
  }
  return res;
}
void updateBaseDisplay() {
  tft.fillRect(4, 30, 254, 74, TFT_NAVY);
  tft.drawRect(4, 30, 254, 74, TFT_CYAN);
  char* endPtr = NULL;
  uint64_t val = strtoull(baseInput.c_str(), &endPtr, srcBase);
  tft.setTextColor(TFT_YELLOW, TFT_NAVY);
  tft.setTextSize(1);
  tft.setCursor(10, 35);
  tft.print("IN (" + String(srcBase) + "): " + (baseInput.length() > 0 ? baseInput : "0"));
  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  tft.setCursor(10, 50);
  tft.print("DEC(10): " + toBaseStr(val, 10));
  tft.setCursor(10, 66);
  tft.print("HEX(16): " + toBaseStr(val, 16));
  tft.setCursor(140, 66);
  tft.print("OCT(8): " + toBaseStr(val, 8));
  tft.setTextColor(TFT_GREEN, TFT_NAVY);
  tft.setCursor(10, 82);
  String binS = toBaseStr(val, 2);
  if (binS.length() > 30) binS = "..." + binS.substring(binS.length() - 27);
  tft.print("BIN(2): " + binS);
}
void drawBaseScreen() {
  tft.fillRect(0, 28, 320, 212, TFT_BLACK);
  updateBaseDisplay();
  // DEL and CLR buttons on the right of the readout box
  tft.fillRoundRect(262, 30, 54, 35, 4, TFT_MAROON);
  tft.drawRoundRect(262, 30, 54, 35, 4, TFT_DARKCYAN);
  tft.setTextColor(TFT_WHITE, TFT_MAROON);
  tft.setTextSize(2);
  tft.setCursor(271, 40);
  tft.print("DEL");
  tft.fillRoundRect(262, 69, 54, 35, 4, 0x4208);
  tft.drawRoundRect(262, 69, 54, 35, 4, TFT_DARKCYAN);
  tft.setTextColor(TFT_WHITE, 0x4208);
  tft.setCursor(271, 79);
  tft.print("CLR");
  const char* localBaseKeys[4][5] = {
    {"0", "1", "2", "3", "BIN"},
    {"4", "5", "6", "7", "OCT"},
    {"8", "9", "A", "B", "DEC"},
    {"C", "D", "E", "F", "HEX"}
  };
  int kx0 = 4, ky0 = 108, kw = 60, kh = 29, gap = 3;
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 5; c++) {
      int x = kx0 + c * (kw + gap);
      int y = ky0 + r * (kh + gap);
      String lbl = localBaseKeys[r][c];
      uint16_t bg = 0x2104;
      if (c == 4) {
        int b = (r == 0) ? 2 : (r == 1) ? 8 : (r == 2) ? 10 : 16;
        bg = (srcBase == b) ? TFT_DARKGREEN : TFT_BLUE;
      }
      tft.fillRoundRect(x, y, kw, kh, 4, bg);
      tft.drawRoundRect(x, y, kw, kh, 4, TFT_DARKCYAN);
      tft.setTextColor(TFT_WHITE, bg);
      tft.setTextSize(lbl.length() >= 3 ? 1 : 2);
      int cw = (lbl.length() >= 3) ? 6 : 12;
      int ch = (lbl.length() >= 3) ? 8 : 16;
      tft.setCursor(x + (kw - lbl.length() * cw) / 2, y + (kh - ch) / 2);
      tft.print(lbl);
    }
  }
}
bool isValidDigitForBase(char ch, int base) {
  int v = (ch >= '0' && ch <= '9') ? (ch - '0') : (ch - 'A' + 10);
  return (v >= 0 && v < base);
}
void handleBaseTouch(int sx, int sy) {
  if (sx >= 262 && sx <= 316) {
    if (sy >= 30 && sy <= 65) {
      if (baseInput.length() > 0) baseInput.remove(baseInput.length() - 1);
      updateBaseDisplay();
      return;
    }
    if (sy >= 69 && sy <= 104) {
      baseInput = "";
      updateBaseDisplay();
      return;
    }
  }
  const char* localBaseKeys[4][5] = {
    {"0", "1", "2", "3", "BIN"},
    {"4", "5", "6", "7", "OCT"},
    {"8", "9", "A", "B", "DEC"},
    {"C", "D", "E", "F", "HEX"}
  };
  int kx0 = 4, ky0 = 108, kw = 60, kh = 29, gap = 3;
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 5; c++) {
      int x = kx0 + c * (kw + gap);
      int y = ky0 + r * (kh + gap);
      if (sx >= x && sx <= x + kw && sy >= y && sy <= y + kh) {
        String k = localBaseKeys[r][c];
        if (c == 4) {
          srcBase = (r == 0) ? 2 : (r == 1) ? 8 : (r == 2) ? 10 : 16;
          baseInput = "";
          drawBaseScreen();
        } else {
          int maxLen = (srcBase == 2) ? 24 : (srcBase == 16) ? 12 : 15;
          if (isValidDigitForBase(k.charAt(0), srcBase) && baseInput.length() < maxLen) {
            baseInput += k;
            updateBaseDisplay();
          }
        }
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
  else if (currentTab == 2) drawSolverScreen();
  else drawBaseScreen();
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
    // Top tab bar switching
    if (sy >= 0 && sy <= 28) {
      int newTab = sx / 80;
      if (newTab >= 0 && newTab <= 3 && newTab != currentTab) {
        currentTab = newTab;
        renderActiveScreen();
        delay(220);
        return;
      }
    }
    // Active tab keypad routing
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
    } else if (currentTab == 3) {
      handleBaseTouch(sx, sy);
      delay(180);
    }
  }
}
