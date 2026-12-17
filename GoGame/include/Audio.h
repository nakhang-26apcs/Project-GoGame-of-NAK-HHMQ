#ifndef AUDIO_H
#define AUDIO_H
#include <QObject>
#include <QSoundEffect>
#include <QMap>
#include <QList>

class Audio : public QObject {
public:
    explicit Audio(QObject* parent = nullptr);
    void setTheme(int theme);
    void setMusicTheme(int theme);
    void setScene(bool playing);
    void setVolume(int music, int effects);
    void play(const QString& name);

private:
    int theme_ = 0, musicVolume_ = 20, soundVolume_ = 65;
    bool playing_ = false;
    int musicTheme_ = 0;
    QSoundEffect music_;
    QMap<QString, QList<QSoundEffect*>> effects_;
    void loadEffect(const QString& name, int count);
    void updateMusic();
};
#endif
