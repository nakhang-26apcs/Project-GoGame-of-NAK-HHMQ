#include "Audio.h"
#include "Assets.h"
#include <QUrl>
#include <algorithm>

Audio::Audio(QObject* parent) : QObject(parent) {
    music_.setLoopCount(QSoundEffect::Infinite);
    setTheme(theme_);
}

void Audio::setTheme(int theme) {
    theme_ = theme;
    for (const auto& group: effects_) qDeleteAll(group);
    effects_.clear();

    // Nạp sẵn nhiều kênh để nước đi sau không cắt tiếng của nước trước.
    loadEffect("hieu_ung_dat_quan", 4);
    loadEffect("hieu_ung_bat_quan", 2);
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
    for (const auto& group: effects_) {
        for (QSoundEffect* effect: group) {
            effect->setVolume(soundVolume_ / 100.0);
            if (soundVolume_ == 0) effect->stop();
        }
    }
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

void Audio::loadEffect(const QString& name, int count) {
    QString path = soundPath(theme_, name);
    if (path.isEmpty()) return;
    for (int i = 0; i < count; ++i) {
        QSoundEffect* effect = new QSoundEffect(this);
        effect->setVolume(soundVolume_ / 100.0);
        effect->setSource(QUrl::fromLocalFile(path));
        effects_[name].append(effect);
    }
}

void Audio::play(const QString& name) {
    if (soundVolume_ == 0) return;
    if (!effects_.contains(name)) loadEffect(name, 1);
    auto& group = effects_[name];
    if (group.isEmpty()) return;

    // Luân phiên các kênh. Nếu tất cả đều bận, phát lại từ kênh cũ nhất.
    QSoundEffect* effect = group.takeFirst();
    group.append(effect);
    if (effect->isPlaying()) effect->stop();
    effect->play();
}
