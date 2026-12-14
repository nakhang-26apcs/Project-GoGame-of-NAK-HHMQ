#include "Audio.h"
#include "Assets.h"
#include <QUrl>
#include <QVariant>
#include <algorithm>

Audio::Audio(QObject* parent) : QObject(parent) {
    music_.setLoopCount(QSoundEffect::Infinite);
}

void Audio::setTheme(int theme) {
    theme_ = theme;
    for (QSoundEffect* effect: effects_) delete effect;
    effects_.clear();
}
void Audio::setMusicTheme(int theme) {
    musicTheme_ = theme;
    updateMusic();
}
void Audio::setScene(bool playing) {
    playing_ = playing;
    updateMusic();
}

void Audio::setVolume(int music, int effects) {
    musicVolume_ = std::clamp(music, 0, 100);
    soundVolume_ = std::clamp(effects, 0, 100);
    music_.setVolume(musicVolume_ / 100.0);
    for (QSoundEffect* effect: effects_) effect->setVolume(soundVolume_ / 100.0);
    updateMusic();
}

void Audio::updateMusic() {
    QString name = playing_ ? "nhac_nen_khi_choi" : "nhac_nen_sanh";
    QString path = soundPath(musicTheme_, name);
    QUrl source = path.isEmpty() ? QUrl() : QUrl::fromLocalFile(path);
    if (music_.source() != source) {
        music_.stop();
        music_.setSource(source);
    }
    music_.setVolume(musicVolume_ / 100.0);
    if (musicVolume_ == 0 || source.isEmpty()) music_.stop();
    else if (!music_.isPlaying()) music_.play();
}

void Audio::play(const QString& name) {
    if (soundVolume_ == 0) return;
    QString path = soundPath(theme_, name);
    if (path.isEmpty()) return;
    if (!effects_.contains(name)) {
        QSoundEffect* effect = new QSoundEffect(this);
        effect->setSource(QUrl::fromLocalFile(path));
        effect->setVolume(soundVolume_ / 100.0);
        effects_[name] = effect;
    }
    QSoundEffect* effect = effects_[name];
    if (effect->status() == QSoundEffect::Ready) effect->play();
    else {
        // Lần đầu phải chờ WAV nạp xong; một kết nối duy nhất, tránh phát lặp ở lần sau.
        effect->setProperty("pending", true);
        if (!effect->property("connected").toBool()) {
            effect->setProperty("connected", true);
            connect(effect, &QSoundEffect::statusChanged, effect, [effect] {
                if (effect->status() == QSoundEffect::Ready && effect->property("pending").toBool()) {
                    effect->setProperty("pending", false);
                    effect->play();
                }
            });
        }
    }
}

