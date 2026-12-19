#include "RobotFace.h"
#include "../../Config.h"

namespace {
constexpr int kEyeW = 40;
constexpr int kEyeH = 30;
constexpr int kLeftX = 12;
constexpr int kRightX = 76;
constexpr int kEyeY = 12;
}

void RobotFace::begin() {
  const uint32_t now = millis();
  lastBlink = now;
  lastSaccade = now;
  lastActivity = now;
  nextBlink = 2600 + random(0, 3000);
  setEmotion(Emotion::SURPRISED, 1100);
}

void RobotFace::setAnimationSpeed(uint8_t value) {
  speed = value > 2 ? 2 : value;
}

void RobotFace::setEmotion(Emotion e, uint32_t durationMs) {
  if (e == current) {
    emotionUntil = millis() + durationMs;
    return;
  }
  previous = current;
  current = e;
  transitionUntil = millis() + 120;
  emotionUntil = millis() + durationMs;
}

void RobotFace::react() {
  const uint32_t now = millis();
  sleeping = false;
  lastActivity = now;
  if (traits.happiness < 100) traits.happiness += 2;
  if (traits.energy > 0) traits.energy -= 1;
  setEmotion(Emotion::HAPPY, 1200);
}

void RobotFace::onNavigation() {
  lastActivity = millis();
  sleeping = false;
  if (traits.curiosity < 100) traits.curiosity += 3;
  setEmotion(Emotion::CURIOUS, 700);
}

void RobotFace::onRapidInput() {
  const uint32_t now = millis();
  if (now - lastPress < 400) {
    if (rapidPresses < 200) rapidPresses++;
  } else {
    rapidPresses = 0;
  }
  lastPress = now;
  if (rapidPresses >= 6) {
    if (traits.anger < 100) traits.anger += 25;
    setEmotion(Emotion::ANGRY, 1600);
    rapidPresses = 0;
  }
}

void RobotFace::drift() {
  // Slow personality drift: idle lowers energy, quiet time raises curiosity.
  if (traits.energy > 5) traits.energy -= 1;
  if (traits.curiosity < 95) traits.curiosity += 1;
  if (traits.happiness > 35) traits.happiness -= 1;
}

void RobotFace::update(uint32_t now, bool userActive) {
  if (userActive) {
    lastActivity = now;
    if (sleeping) {
      sleeping = false;
      wakeUntil = now + 900;
      setEmotion(Emotion::SURPRISED, 900);
    }
  }

  if (!sleeping && now - lastActivity > sleepAfterMs) {
    sleeping = true;
    setEmotion(Emotion::SLEEPING, 60000);
  } else if (!sleeping && now - lastActivity > sleepAfterMs / 2 &&
             current == Emotion::NEUTRAL) {
    setEmotion(Emotion::SLEEPY, 5000);
  }

  if (emotionUntil && now > emotionUntil && !sleeping) {
    current = Emotion::NEUTRAL;
    emotionUntil = 0;
  }

  const uint16_t base = speed == 0 ? 4200 : (speed == 2 ? 1500 : 2600);
  if (!sleeping && now - lastBlink > nextBlink) {
    blinkPhase = 1;
    blinkTicks = 0;
    asymmetricBlink = random(0, 5) == 0;
    lastBlink = now;
    nextBlink = base + random(0, 2200);
  }

  if (blinkPhase != 0) {
    blinkTicks++;
    if (blinkTicks >= (speed == 2 ? 2 : 3)) {
      blinkTicks = 0;
      blinkPhase = (blinkPhase + 1) & 3;
      if (blinkPhase == 0) {
        asymmetricBlink = false;
      }
    }
  }

  if (now - lastSaccade > (speed == 2 ? 900 : 1700)) {
    lastSaccade = now;
    pupilX = static_cast<int8_t>(random(0, 5) - 2);
    pupilY = static_cast<int8_t>(random(0, 3) - 1);
    if (traits.curiosity > 70 && random(0, 100) < 25) {
      setEmotion(Emotion::CURIOUS, 900);
    }
  }

  if (now % 1000 < 25) drift();
}

int RobotFace::eyeHeight() const {
  switch (current) {
    case Emotion::SURPRISED: return 36;
    case Emotion::SHY: return 18;
    case Emotion::SLEEPY: return 14;
    case Emotion::BORED: return 20;
    default: return kEyeH;
  }
}

void RobotFace::drawEyes(U8G2& d, bool leftClosed, bool rightClosed) {
  const int h = eyeHeight();
  const int y = kEyeY + (kEyeH - h) / 2;

  auto eye = [&](int x, bool closed, int offset) {
    if (closed) {
      d.drawLine(x, y + h / 2, x + kEyeW, y + h / 2);
      d.drawLine(x + 4, y + h / 2 + 2, x + kEyeW - 4, y + h / 2 + 2);
      return;
    }
    d.drawRBox(x, y, kEyeW, h, 6);
    const int px = x + kEyeW / 2 - 4 + offset * 4;
    const int py = y + h / 2 + pupilY * 3;
    d.setDrawColor(0);
    d.drawDisc(px, py, current == Emotion::LOVE ? 8 : 5);
    d.setDrawColor(1);
    d.drawDisc(px - 2, py - 2, 1);
  };

  if (current == Emotion::LOVE) {
    // heart shaped eyes
    auto heart = [&](int cx, int cy) {
      d.drawDisc(cx - 5, cy - 3, 5);
      d.drawDisc(cx + 5, cy - 3, 5);
      d.drawTriangle(cx - 10, cy - 1, cx + 10, cy - 1, cx, cy + 12);
    };
    heart(kLeftX + kEyeW / 2, 30);
    heart(kRightX + kEyeW / 2, 30);
    return;
  }

  eye(kLeftX, leftClosed, pupilX);
  eye(kRightX, rightClosed, -pupilX);

  switch (current) {
    case Emotion::ANGRY:
      d.drawLine(kLeftX - 2, y - 4, kLeftX + kEyeW, y + 2);
      d.drawLine(kRightX, y + 2, kRightX + kEyeW + 2, y - 4);
      break;
    case Emotion::SAD:
      d.drawLine(kLeftX - 2, y + 2, kLeftX + kEyeW, y - 3);
      d.drawLine(kRightX, y - 3, kRightX + kEyeW + 2, y + 2);
      break;
    case Emotion::CONFUSED:
      d.drawLine(kLeftX, y - 4, kLeftX + kEyeW, y - 1);
      break;
    case Emotion::EXCITED:
      d.drawLine(kLeftX - 1, y - 3, kLeftX + kEyeW + 1, y - 3);
      d.drawLine(kRightX - 1, y - 3, kRightX + kEyeW + 1, y - 3);
      break;
    default:
      break;
  }
}

void RobotFace::drawMouth(U8G2& d) {
  switch (current) {
    case Emotion::HAPPY:
    case Emotion::LAUGHING:
      d.drawLine(52, 50, 58, 55);
      d.drawLine(58, 55, 70, 55);
      d.drawLine(70, 55, 76, 50);
      break;
    case Emotion::SAD:
    case Emotion::CRYING:
      d.drawLine(52, 56, 58, 51);
      d.drawLine(58, 51, 70, 51);
      d.drawLine(70, 51, 76, 56);
      break;
    case Emotion::ANGRY:
      d.drawBox(52, 50, 24, 3);
      break;
    case Emotion::SURPRISED:
      d.drawCircle(64, 54, 4);
      break;
    case Emotion::SHY:
      d.drawLine(56, 54, 72, 54);
      break;
    case Emotion::NEUTRAL:
    case Emotion::BORED:
      d.drawLine(56, 54, 72, 54);
      break;
    default:
      break;
  }
}

void RobotFace::drawTears(U8G2& d, uint32_t now) {
  const int phase = (now / 180) % 3;
  d.drawDisc(kLeftX + 8, 40 + phase * 5, 2);
  d.drawDisc(kRightX + 30, 40 + ((phase + 1) % 3) * 5, 2);
}

void RobotFace::draw(DisplayDriver& display) {
  U8G2& d = display.raw();
  d.clearBuffer();

  const bool closing = blinkPhase == 1 || blinkPhase == 2;
  bool leftClosed = sleeping || closing;
  bool rightClosed = sleeping || closing;

  if (asymmetricBlink && closing) {
    rightClosed = false;
  }
  if (current == Emotion::SLEEPY) {
    leftClosed = true;
    rightClosed = true;
  }
  if (current == Emotion::LAUGHING) {
    leftClosed = true;
    rightClosed = true;
  }

  drawEyes(d, leftClosed, rightClosed);
  drawMouth(d);
  if (current == Emotion::CRYING) drawTears(d, millis());

  if (sleeping) {
    d.setFont(u8g2_font_6x10_tf);
    d.drawStr(96, 16, "z");
    d.setFont(u8g2_font_5x8_tf);
    d.drawStr(104, 10, "z");
    d.setFont(u8g2_font_6x10_tf);
  }

  display.present();
}
