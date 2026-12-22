#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QAbstractListModel>
#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <QVariantList>
#include <QHash>
#include <QByteArray>
#include <QModelIndex>
#include <QFile>
#include <QSettings>
#include <QDebug>
#include <QUrl>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>
#include <QStandardPaths>
#include <QCoreApplication>

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <chrono>
#include <filesystem>
#include <map>

namespace fs = std::filesystem;

struct Channel {
    std::string name;
    std::string url;
    std::string icon;
    bool is_jtv = false;
    int target_line = 0;
};

struct RutubeVideo {
    QString title;
    QString url;
    bool isSelected = false;
};

std::string trim_cr(std::string str) {
    str.erase(std::remove(str.begin(), str.end(), '\r'), str.end());
    return str;
}

std::string to_lower(std::string str) {
    std::transform(str.begin(), str.end(), str.begin(), ::tolower);
    return str;
}

std::string clean_channel_name(std::string name) {
    name = to_lower(name);
    std::vector<std::string> trash = {"*", "hd", "хд", "канал", "тв"};
    for (const auto& word : trash) {
        size_t pos = name.find(word);
        while (pos != std::string::npos) {
            name.erase(pos, word.length());
            pos = name.find(word);
        }
    }
    std::string clean_str = "";
    for (char c : name) {
        if (c != '-' && c != '_' && c != '!' && c != '%' && c != ' ') {
            clean_str += c;
        }
    }
    return clean_str;
}

std::string transliterate_russian(std::string text) {
    static const std::map<std::string, std::string> cyr_to_lat = {
        {"а", "a"}, {"б", "b"}, {"в", "v"}, {"г", "g"}, {"д", "d"}, {"е", "e"}, {"ё", "e"},
        {"ж", "zh"}, {"з", "z"}, {"и", "i"}, {"й", "y"}, {"к", "k"}, {"л", "l"}, {"м", "m"},
        {"н", "n"}, {"о", "o"}, {"п", "p"}, {"р", "r"}, {"с", "s"}, {"т", "t"}, {"у", "u"},
        {"ф", "f"}, {"х", "kh"}, {"ц", "ts"}, {"ч", "ch"}, {"ш", "sh"}, {"щ", "shch"},
        {"ы", "y"}, {"э", "e"}, {"ю", "yu"}, {"я", "ya"}
    };
    std::string result = "";
    for (size_t i = 0; i < text.length(); ) {
        if ((unsigned char)text[i] == 0xD0 || (unsigned char)text[i] == 0xD1) {
            std::string cyr_char = text.substr(i, 2);
            if (cyr_to_lat.count(cyr_char)) result += cyr_to_lat.at(cyr_char);
            else result += cyr_char;
            i += 2;
        } else {
            result += text[i]; i++;
        }
    }
    return result;
}

void apply_bilingual_bridge(Channel& ch) {
    std::string name_check = clean_channel_name(ch.name);
    std::string clean_logo_name = "";
    ch.is_jtv = false;
    ch.target_line = 0;
    ch.icon = "";
    if (name_check.find("первы") != std::string::npos || name_check.find("1") != std::string::npos) {
        clean_logo_name = "1tv"; ch.target_line = 1;
    } else if (name_check.find("росси") != std::string::npos || name_check.find("rossi") != std::string::npos) {
        clean_logo_name = "russia1"; ch.target_line = 2;
    } else if (name_check.find("рен") != std::string::npos || name_check.find("ren") != std::string::npos) {
        clean_logo_name = "rentv"; ch.target_line = 3;
    } else if (name_check.find("че") != std::string::npos || name_check.find("che") != std::string::npos) {
        clean_logo_name = "che"; ch.target_line = 4;
    } else if (name_check.find("стс") != std::string::npos || name_check.find("sts") != std::string::npos) {
        clean_logo_name = "ctc"; ch.target_line = 5;
    } else if (name_check.find("5") != std::string::npos || name_check.find("пяты") != std::string::npos) {
        clean_logo_name = "5"; ch.target_line = 6;
    } else if (name_check.find("2x2") != std::string::npos || name_check.find("2х2") != std::string::npos) {
        clean_logo_name = "2x2"; ch.target_line = 7;
    } else {
        clean_logo_name = transliterate_russian(name_check);
    }
    ch.icon = clean_logo_name;
}

std::string utf8_to_lower_clean(std::string str) {
    static const std::map<std::string, std::string> up_to_low = {
        {"А","а"},{"Б","б"},{"В","в"},{"Г","г"},{"Д","д"},{"Е","е"},{"Ё","е"},
        {"Ж","ж"},{"З","з"},{"И","и"},{"Й","й"},{"К","к"},{"Л","л"},{"М","м"},
        {"Н","н"},{"О","о"},{"П","п"},{"Р","р"},{"С","с"},{"Т","т"},{"У","у"},
        {"Ф","ф"},{"Х","х"},{"Ц","ц"},{"Ч","ч"},{"Ш","ш"},{"Щ","щ"},{"Ъ",""},
        {"Ы","ы"},{"Ь",""},{"Э","э"},{"Ю","ю"},{"Я","я"},{"ё","е"},{"ь",""},{"ъ",""}
    };
    std::string out;
    for (size_t i = 0; i < str.size(); ) {
        unsigned char c = static_cast<unsigned char>(str[i]);
        if ((c == 0xD0 || c == 0xD1) && i + 1 < str.size()) {
            std::string sym = str.substr(i, 2);
            if (up_to_low.count(sym)) out += up_to_low.at(sym);
            else out += sym;
            i += 2;
        } else {
            if (std::isalnum(c)) out += static_cast<char>(std::tolower(c));
            i++;
        }
    }
    return out;
}

std::string clean_for_search(std::string str) {
    // Убираем скобки (Город) и мусорные слова перед очисткой
    size_t p1 = str.find('(');
    if (p1 != std::string::npos) str = str.substr(0, p1);
    std::string low = utf8_to_lower_clean(str);
    for (const auto& w : {"fullhd", "fhd", "uhd", "4k", "hd", "телеканал", "канал", "тв", "tv"}) {
        if (low.size() > std::string(w).size() + 1) {
            size_t pos = low.find(w);
            if (pos != std::string::npos && (pos == 0 || pos + std::string(w).size() == low.size())) {
                low.erase(pos, std::string(w).size());
            }
        }
    }
    return low;
}

std::vector<std::string> get_logo_search_dirs() {
    std::string home_dir = std::getenv("HOME") ? std::getenv("HOME") : "";
    std::string app_dir = QCoreApplication::applicationDirPath().toStdString();
    return {
        home_dir + "/.local/share/ussm-tv/my_logos/",
        app_dir + "/my_logos/",
        app_dir + "/../my_logos/",
        home_dir + "/super_tv_final/my_logos/",
        app_dir + "/icons/",
        app_dir + "/../icons/",
        home_dir + "/.local/share/ussm-tv/icons/",
        home_dir + "/super_tv_final/icons/"
    };
}

std::string find_potential_icon(const Channel& ch) {
    std::vector<std::string> exts = { ".png", ".jpg", ".jpeg", ".svg", ".PNG", ".JPG" };
    auto dirs = get_logo_search_dirs();

    if (!ch.icon.empty()) {
        for (const auto& dir : dirs) {
            if (!fs::exists(dir)) continue;
            for (const auto& ext : exts) {
                std::string full_path = dir + ch.icon + ext;
                if (fs::exists(full_path)) return full_path;
            }
        }
    }

    std::string target_clean = clean_for_search(ch.name);
    std::string target_translit = clean_for_search(ch.icon);
    std::string target_translit_from_name = transliterate_russian(target_clean);

    for (const auto& icon_dir : dirs) {
        if (!fs::exists(icon_dir)) continue;
        for (const auto& entry : fs::directory_iterator(icon_dir)) {
            if (!entry.is_regular_file()) continue;
            fs::path file_path = entry.path();
            std::string ext = file_path.extension().string();
            if (std::find(exts.begin(), exts.end(), ext) == exts.end()) continue;
            std::string stem_raw = utf8_to_lower_clean(file_path.stem().string());
            std::string stem_clean = clean_for_search(file_path.stem().string());
            std::string stem_trans = transliterate_russian(stem_clean);

            if ((!target_clean.empty() && (stem_raw == target_clean || stem_clean == target_clean)) ||
                (!target_translit.empty() && (stem_raw == target_translit || stem_clean == target_translit || stem_trans == target_translit)) ||
                (!target_translit_from_name.empty() && (stem_raw == target_translit_from_name || stem_trans == target_translit_from_name))) {
                return file_path.string();
            }
        }
    }
    return "";
}

std::string load_jtv_program(int target_line) {
    if (target_line <= 0) return "Живой эфир";
    std::string home_dir = std::getenv("HOME") ? std::getenv("HOME") : "";
    std::string data_path = home_dir + "/iptv/tv_program.txt";
    std::ifstream file(data_path);
    if (!file.is_open()) return "Живой эфир";
    std::string line; int current_line = 0;
    while (std::getline(file, line)) {
        current_line++;
        if (current_line == target_line) {
            file.close();
            size_t pipe_pos = line.find('|');
            if (pipe_pos != std::string::npos) {
                std::string now_s = line.substr(0, pipe_pos);
                now_s.erase(0, now_s.find_first_not_of(" \t"));
                now_s.erase(now_s.find_last_not_of(" \t") + 1);
                return now_s;
            }
            return line;
        }
    }

    file.close();
    return "Живой эфир";
}

class ConfigManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(int timeout READ timeout WRITE setTimeout NOTIFY timeoutChanged)
public:
    ConfigManager(QObject *parent = nullptr) : QObject(parent) {
        std::string home_dir = std::getenv("HOME") ? std::getenv("HOME") : "";
        std::string cfg_dir = home_dir + "/.config/ussm-tv";
        try { fs::create_directories(cfg_dir); } catch (...) {}
        m_configPath = QString::fromStdString(cfg_dir + "/config.ini");
        std::string legacy_cfg = home_dir + "/super_tv_final/config.ini";
        if (!QFile::exists(m_configPath) && QFile::exists(QString::fromStdString(legacy_cfg))) {
            QFile::copy(QString::fromStdString(legacy_cfg), m_configPath);
        }
        QSettings settings(m_configPath, QSettings::IniFormat);
        m_volume = settings.value("Player/volume", 80).toInt();
        m_timeout = settings.value("Player/timeout", 4000).toInt();
        m_favorites = settings.value("Player/favorites", QStringList()).toStringList();
    }
    int volume() const { return m_volume; }
    void setVolume(int vol) {
        if (m_volume != vol) {
            m_volume = vol;
            QSettings settings(m_configPath, QSettings::IniFormat);
            settings.setValue("Player/volume", m_volume);
            emit volumeChanged();
        }
    }
    int timeout() const { return m_timeout; }
    void setTimeout(int t) {
        if (m_timeout != t) {
            m_timeout = t;
            QSettings settings(m_configPath, QSettings::IniFormat);
            settings.setValue("Player/timeout", m_timeout);
            emit timeoutChanged();
        }
    }
    bool isFavorite(const std::string& channelName) const {
        return m_favorites.contains(QString::fromStdString(channelName));
    }
    void addFavorite(const std::string& channelName) {
        QString qName = QString::fromStdString(channelName);
        if (!m_favorites.contains(qName)) {
            m_favorites.append(qName);
            QSettings settings(m_configPath, QSettings::IniFormat);
            settings.setValue("Player/favorites", m_favorites);
        }
    }
    void removeFavorite(const std::string& channelName) {
        QString qName = QString::fromStdString(channelName);
        if (m_favorites.contains(qName)) {
            m_favorites.removeAll(qName);
            QSettings settings(m_configPath, QSettings::IniFormat);
            settings.setValue("Player/favorites", m_favorites);
        }
    }
signals:
    void volumeChanged();
    void timeoutChanged();
private:
    QString m_configPath;
    int m_volume;
    int m_timeout;
    QStringList m_favorites;
};

bool is_playing_lock = false;
std::chrono::steady_clock::time_point lock_time;

void play_channel(const Channel& ch, ConfigManager* config) {
    auto now = std::chrono::steady_clock::now();
    if (is_playing_lock) {
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - lock_time).count();
        if (elapsed < 2) return;
    }
    is_playing_lock = true; lock_time = now;

    std::string now_show = ch.target_line > 0 ? load_jtv_program(ch.target_line) : "Живой эфир";
    std::string icon_path = find_potential_icon(ch);
    std::string icon_flag = icon_path.empty() ? "" : " -i \"" + icon_path + "\"";

    std::string title = "📺 " + ch.name;
    std::string text = "<span color='#9ee7dc'><b>СЕЙЧАС:</b></span> " + now_show;
    std::string notify_cmd = "notify-send -t 8000" + icon_flag + " \"" + title + "\" \"" + text + "\" &";
    std::system(notify_cmd.c_str());

    std::system("pkill -9 mpv 2>/dev/null");
    std::system("rm -f /tmp/ussm-mpv.sock 2>/dev/null");
    int volume = (config) ? config->volume() : 80;

    QSettings settings("USSM", "TVPlayer");
    int savedWidth = settings.value("mpv/width", 640).toInt();
    int savedHeight = settings.value("mpv/height", 360).toInt();
    bool stayOnTop = settings.value("options/stayOnTop", false).toBool();
    QString aspectRatio = settings.value("options/aspectRatio", "auto").toString();

    std::string home_dir = std::getenv("HOME") ? std::getenv("HOME") : "";
    std::string shot_dir = home_dir + "/Pictures/TV_Shots";
    try { fs::create_directories(shot_dir); } catch (...) {}

    QProcess *mpvProcess = new QProcess();
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("LIBGL_ALWAYS_SOFTWARE", "1");
    mpvProcess->setProcessEnvironment(env);
    QStringList arguments;
    arguments << "--title=ussm-video" << QString("--geometry=%1x%2").arg(savedWidth).arg(savedHeight);
    arguments << QString("--volume=%1").arg(volume) << "--user-agent=BorPas-IPTV/1.0";
    arguments << "--input-ipc-server=/tmp/ussm-mpv.sock";
    arguments << QString("--screenshot-directory=%1").arg(QString::fromStdString(shot_dir));
    arguments << "--screenshot-format=png" << "--screenshot-template=TV_%F_%P";
    if (stayOnTop) arguments << "--ontop";
    if (aspectRatio != "auto" && !aspectRatio.isEmpty()) arguments << QString("--aspect=%1").arg(aspectRatio);
    arguments << QString::fromStdString(ch.url);
    mpvProcess->startDetached("mpv", arguments);
    delete mpvProcess;
}

std::vector<Channel> parse_m3u_file(const std::string& playlistPath) {
    std::vector<Channel> parsed;
    std::ifstream file(playlistPath);
    if (!file.is_open()) return parsed;

    std::string line, current_name = "";
    while (std::getline(file, line)) {
        line = trim_cr(line);
        if (line.rfind("#EXTINF:", 0) == 0) {
            size_t comma_pos = line.find_last_of(',');
            if (comma_pos != std::string::npos) current_name = line.substr(comma_pos + 1);
        } else if (line.rfind("http", 0) == 0 && !current_name.empty()) {
            Channel ch;
            ch.name = current_name;
            ch.url = line;
            apply_bilingual_bridge(ch);
            parsed.push_back(ch);
            current_name = "";
        }
    }
    file.close();
    return parsed;
}

class ChannelModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum ChannelRoles {
        NameRole = Qt::UserRole + 1,
        EpgRole,
        FavoriteRole,
        LogoPathRole
    };

    ChannelModel(std::vector<Channel>& channels, ConfigManager* config, QObject *parent = nullptr)
        : QAbstractListModel(parent), m_channels(channels), m_config(config) {
        if (m_config) {
            for (auto& ch : m_channels) ch.is_jtv = m_config->isFavorite(ch.name);
        }
        m_allChannels = m_channels;
    }

    int rowCount(const QModelIndex &parent = QModelIndex()) const override {
        return parent.isValid() ? 0 : static_cast<int>(m_channels.size());
    }

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override {
        if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(m_channels.size()))
            return QVariant();
        const Channel &ch = m_channels[index.row()];
        if (role == NameRole) return QString::fromStdString(ch.name);
        if (role == EpgRole) return QString::fromStdString(load_jtv_program(ch.target_line));
        if (role == FavoriteRole) return ch.is_jtv;
        if (role == LogoPathRole) {
            std::string found = find_potential_icon(ch);
            return found.empty() ? QString("") : QString::fromStdString(found) + "?v=" + QString::number(m_logoVersion);
        }
        return QVariant();
    }

    QHash<int, QByteArray> roleNames() const override {
        QHash<int, QByteArray> roles;
        roles[NameRole] = "name";
        roles[EpgRole] = "epg";
        roles[FavoriteRole] = "isFavorite";
        roles[LogoPathRole] = "logoPath";
        return roles;
    }

    Q_INVOKABLE void selectChannel(int index) {
        if (index >= 0 && index < static_cast<int>(m_channels.size())) play_channel(m_channels[index], m_config);
    }

    Q_INVOKABLE void toggleFavorite(int index) {
        if (index < 0 || index >= static_cast<int>(m_channels.size())) return;
        Channel &ch = m_channels[index];
        ch.is_jtv = !ch.is_jtv;
        if (m_config) {
            if (ch.is_jtv) m_config->addFavorite(ch.name);
            else m_config->removeFavorite(ch.name);
        }
        for (auto& orig : m_allChannels) {
            if (orig.name == ch.name) { orig.is_jtv = ch.is_jtv; break; }
        }
        QModelIndex modelIdx = createIndex(index, 0);
        emit dataChanged(modelIdx, modelIdx, {FavoriteRole});
    }

    Q_INVOKABLE void setFilter(int filterMode) {
        beginResetModel();
        m_channels.clear();
        if (filterMode == 0) m_channels = m_allChannels;
        else {
            for (const auto& ch : m_allChannels) {
                if (ch.is_jtv) m_channels.push_back(ch);
            }
        }
        endResetModel();
    }

    Q_INVOKABLE void loadCustomPlaylist(const QString &fileUrl) {
        QString cleanUrl = fileUrl.startsWith("file://") ? fileUrl.mid(7) : fileUrl;
        std::string path = cleanUrl.toStdString();
        if (!fs::exists(path)) path = QUrl(fileUrl).toLocalFile().toStdString();
        auto loaded = parse_m3u_file(path);
        if (loaded.empty()) return;

        std::string home_dir = std::getenv("HOME") ? std::getenv("HOME") : "";
        std::string cfg_dir = home_dir + "/.config/ussm-tv";
        try {
            fs::create_directories(cfg_dir);
            fs::copy_file(path, cfg_dir + "/universal.m3u8", fs::copy_options::overwrite_existing);
        } catch (...) {}

        if (m_config) {
            for (auto& ch : loaded) ch.is_jtv = m_config->isFavorite(ch.name);
        }
        beginResetModel();
        m_allChannels = loaded;
        m_channels = loaded;
        endResetModel();
        QProcess::startDetached("notify-send", {"-t", "3500", "📺 Плейлист загружен", QString("Каналов: %1").arg(loaded.size())});
    }

    Q_INVOKABLE void assignLogo(int index, const QString &sourceFileUrl) {
        if (index < 0 || index >= static_cast<int>(m_channels.size())) return;
        QString cleanUrl = sourceFileUrl.startsWith("file://") ? sourceFileUrl.mid(7) : sourceFileUrl;
        std::string src_path = cleanUrl.toStdString();
        if (!fs::exists(src_path)) src_path = QUrl(sourceFileUrl).toLocalFile().toStdString();
        if (!fs::exists(src_path)) return;

        Channel &ch = m_channels[index];
        std::string home_dir = std::getenv("HOME") ? std::getenv("HOME") : "";
        std::string icon_dir = home_dir + "/.local/share/ussm-tv/my_logos/";
        try { fs::create_directories(icon_dir); } catch (...) {}
        std::string ext = fs::path(src_path).extension().string();
        if (ext.empty()) ext = ".png";
        std::string dest_path = icon_dir + ch.icon + ext;
        try {
            if (fs::exists(dest_path)) fs::remove(dest_path);
            fs::copy_file(src_path, dest_path);
            m_logoVersion++;
            beginResetModel();
            endResetModel();
        } catch (...) {}
    }

private:
    std::vector<Channel> m_channels;
    std::vector<Channel> m_allChannels;
    ConfigManager* m_config;
    int m_logoVersion = 0;
};

class PlayerSettings : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString epgCacheUrl READ epgCacheUrl CONSTANT)
public:
    explicit PlayerSettings(QObject *parent = nullptr) : QObject(parent) {}

    QString epgCacheUrl() const {
        QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);
        return "file://" + cacheDir + "/tv_epg/epg_fast.json";
    }

    Q_INVOKABLE void save(int x, int y, int width, int height, bool stayOnTop, bool autoStart, const QString &aspect) {
        QSettings settings("USSM", "TVPlayer");
        settings.setValue("geometry/x", x);
        settings.setValue("geometry/y", y);
        settings.setValue("geometry/width", width);
        settings.setValue("geometry/height", height);
        settings.setValue("options/stayOnTop", stayOnTop);
        settings.setValue("options/autoStart", autoStart);
        settings.setValue("options/aspectRatio", aspect);
    }

    Q_INVOKABLE void setMpvWindowSize(int width, int height) {
        QSettings settings("USSM", "TVPlayer");
        settings.setValue("mpv/width", width);
        settings.setValue("mpv/height", height);
        QString command = QString("wmctrl -r 'ussm-video' -e 0,-1,-1,%1,%2").arg(width).arg(height);
        QProcess::startDetached("sh", QStringList() << "-c" << command);
    }

    Q_INVOKABLE QVariantMap load() {
        QSettings settings("USSM", "TVPlayer");
        QVariantMap map;
        map["x"] = settings.value("geometry/x", 100);
        map["y"] = settings.value("geometry/y", 100);
        map["width"] = settings.value("geometry/width", 360);
        map["height"] = settings.value("geometry/height", 620);
        map["stayOnTop"] = settings.value("options/stayOnTop", false);
        map["autoStart"] = settings.value("options/autoStart", false);
        map["aspectRatio"] = settings.value("options/aspectRatio", "auto");
        return map;
    }

    Q_INVOKABLE void searchRutube(const QString &keyword) {
        if (keyword.trimmed().isEmpty()) return;
        QProcess *curlProcess = new QProcess(this);
        QString encoded = QString::fromUtf8(QUrl::toPercentEncoding(keyword));
        QString apiUrl = QString("https://rutube.ru") + "/api/search/video/?query=" + encoded + "&page=1&limit=50&output=json";
        QStringList args;
        args << "-s" << "-L" << "-k" << "-A" << "Mozilla/5.0 (X11; Linux x86_64; rv:130.0) Gecko/20100101 Firefox/130.0" << apiUrl;

        connect(curlProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this, [this, curlProcess]() {
            QJsonDocument doc = QJsonDocument::fromJson(curlProcess->readAllStandardOutput());
            QVariantList qmlResults;
            m_searchResults.clear();
            if (!doc.isNull() && doc.isObject()) {
                QJsonArray resultsArr = doc.object()["results"].toArray();
                for (int i = 0; i < resultsArr.size(); ++i) {
                    QJsonObject videoObj = resultsArr[i].toObject();
                    RutubeVideo vid;
                    vid.title = videoObj["title"].toString();
                    QString videoId = videoObj["id"].toString();
                    vid.url = !videoId.isEmpty()
                        ? (QString("https://rutube.ru") + "/video/" + videoId + "/")
                        : videoObj["url"].toString();
                    if (vid.title.isEmpty() || vid.url.isEmpty()) continue;
                    m_searchResults.push_back(vid);
                    QVariantMap map;
                    map["videoTitle"] = vid.title;
                    map["isSelected"] = false;
                    qmlResults.append(map);
                }
            }
            emit rutubeSearchFinished(qmlResults);
            curlProcess->deleteLater();
        });
        curlProcess->start("/usr/bin/curl", args);
    }

    Q_INVOKABLE void downloadSelectedRutube() {
        std::string home_dir = std::getenv("HOME") ? std::getenv("HOME") : "";
        std::string dl_dir = home_dir + "/Videos/USSM_TV";
        try { fs::create_directories(dl_dir); } catch (...) {}
        for (const auto& vid : m_searchResults) {
            if (vid.isSelected) {
                QProcess *dlProcess = new QProcess(this);
                QString safeTitle = vid.title;
                safeTitle.replace(QRegularExpression("[^a-zA-Zа-яА-ЯёЁ0-9_-]"), "_");
                QString savePath = QString::fromStdString(dl_dir) + "/" + safeTitle + ".mp4";
                connect(dlProcess, &QProcess::finished, this, [dlProcess, savePath](int exitCode, QProcess::ExitStatus exitStatus) {
                    if (exitStatus == QProcess::NormalExit && exitCode == 0)
                        QProcess::startDetached("notify-send", {"-t", "4000", "📥 Rutube скачан", savePath});
                    dlProcess->deleteLater();
                });
                dlProcess->start("yt-dlp", {"-f", "bestvideo[height<=480]+bestaudio/best[height<=480]/best", "-o", savePath, vid.url});
            }
        }
    }

    Q_INVOKABLE void setVideoSelected(int index, bool selected) {
        if (index >= 0 && index < static_cast<int>(m_searchResults.size()))
            m_searchResults[index].isSelected = selected;
    }

    Q_INVOKABLE void startPlaybackOfSelected() {
        if (m_searchResults.empty()) return;
        QStringList selectedUrls;
        for (const auto &item : m_searchResults) {
            if (item.isSelected && !item.url.isEmpty()) selectedUrls << item.url;
        }
        if (selectedUrls.isEmpty() && !m_searchResults[0].url.isEmpty())
            selectedUrls << m_searchResults[0].url;
        if (selectedUrls.isEmpty()) return;
        std::system("pkill -9 mpv 2>/dev/null; rm -f /tmp/ussm-mpv.sock 2>/dev/null");

        QSettings settings("USSM", "TVPlayer");
        int savedWidth = settings.value("mpv/width", 640).toInt();
        int savedHeight = settings.value("mpv/height", 360).toInt();
        bool stayOnTop = settings.value("options/stayOnTop", false).toBool();
        QString aspectRatio = settings.value("options/aspectRatio", "auto").toString();

        std::string home_dir = std::getenv("HOME") ? std::getenv("HOME") : "";
        std::string shot_dir = home_dir + "/Pictures/TV_Shots";
        try { fs::create_directories(shot_dir); } catch (...) {}

        QProcess *mpvProcess = new QProcess();
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert("LIBGL_ALWAYS_SOFTWARE", "1");
        mpvProcess->setProcessEnvironment(env);

        QStringList args = {
            "--title=ussm-video", QString("--geometry=%1x%2").arg(savedWidth).arg(savedHeight),
            "--user-agent=Mozilla/5.0 (X11; Linux x86_64; rv:130.0) Gecko/20100101 Firefox/130.0",
            "--hwdec=no", "--ytdl-format=bestvideo[height<=480]+bestaudio/best[height<=480]/best",
            "--profile=fast", "--input-ipc-server=/tmp/ussm-mpv.sock",
            QString("--screenshot-directory=%1").arg(QString::fromStdString(shot_dir)),
            "--screenshot-format=png", "--screenshot-template=TV_%F_%P"
        };
        if (stayOnTop) args << "--ontop";
        if (aspectRatio != "auto" && !aspectRatio.isEmpty()) args << QString("--aspect=%1").arg(aspectRatio);
        args << selectedUrls;
        mpvProcess->startDetached("mpv", args);
        delete mpvProcess;
    }

    Q_INVOKABLE void takeScreenshot() {
        QProcess::startDetached("sh", {"-c", "echo '{ \"command\": [\"screenshot\"] }' | socat - /tmp/ussm-mpv.sock >/dev/null 2>&1"});
        QProcess::startDetached("notify-send", {"-t", "2500", "📷 Скриншот ТВ", "Сохранено в ~/Pictures/TV_Shots/"});
    }

    Q_INVOKABLE bool toggleRecord(const QString &channelName) {
        m_isRecording = !m_isRecording;
        if (m_isRecording) {
            std::string home_dir = std::getenv("HOME") ? std::getenv("HOME") : "";
            std::string rec_dir = home_dir + "/Videos/TV_Rec";
            try { fs::create_directories(rec_dir); } catch (...) {}
            QString safeCh = channelName.isEmpty() ? "Stream" : channelName;
            safeCh.replace(QRegularExpression("[^a-zA-Zа-яА-ЯёЁ0-9_-]"), "_");
            QString ts = QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss");
            QString filePath = QString::fromStdString(rec_dir) + "/" + safeCh + "_" + ts + ".ts";
            QString cmd = QString("echo '{ \"command\": [\"set_property\", \"stream-record\", \"%1\"] }' | socat - /tmp/ussm-mpv.sock >/dev/null 2>&1").arg(filePath);
            QProcess::startDetached("sh", {"-c", cmd});
            QProcess::startDetached("notify-send", {"-t", "4000", "⏺ Запись эфира", "Пишем: " + safeCh + "_" + ts + ".ts"});
        } else {
            QProcess::startDetached("sh", {"-c", "echo '{ \"command\": [\"set_property\", \"stream-record\", \"\"] }' | socat - /tmp/ussm-mpv.sock >/dev/null 2>&1"});
            QProcess::startDetached("notify-send", {"-t", "3000", "⏹ Запись остановлена", "Файл в ~/Videos/TV_Rec/"});
        }
        return m_isRecording;
    }

    Q_INVOKABLE void syncEpg(bool force = false) {
        std::string home_dir = std::getenv("HOME") ? std::getenv("HOME") : "";
        QString scriptPath = QString::fromStdString(home_dir + "/.local/bin/epg_sync.py");
        if (!QFile::exists(scriptPath)) scriptPath = QCoreApplication::applicationDirPath() + "/epg_sync.py";
        if (!QFile::exists(scriptPath)) return;
        QProcess *epgProc = new QProcess(this);
        QStringList args = {scriptPath};
        if (force) args << "--force";
        connect(epgProc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this, [this, epgProc, force](int, QProcess::ExitStatus) {
            emit epgSyncFinished();
            if (force) QProcess::startDetached("notify-send", {"-t", "3500", "📺 Программа EPG", "Телепрограмма обновлена!"});
            epgProc->deleteLater();
        });
        epgProc->start("/usr/bin/python3", args);
    }

signals:
    void rutubeSearchFinished(const QVariantList &results);
    void epgSyncFinished();

private:
    std::vector<RutubeVideo> m_searchResults;
    bool m_isRecording = false;
};

int main(int argc, char *argv[])
{
    qputenv("QML_XHR_ALLOW_FILE_READ", "1");
    QGuiApplication app(argc, argv);

    std::string home_dir = std::getenv("HOME") ? std::getenv("HOME") : "";
    std::string app_dir = QCoreApplication::applicationDirPath().toStdString();
    std::vector<std::string> playlist_candidates = {
        "universal.m3u8", "../universal.m3u8",
        app_dir + "/universal.m3u8", app_dir + "/../universal.m3u8",
        home_dir + "/.config/ussm-tv/universal.m3u8"
    };

    std::vector<Channel> all_channels;
    for (const auto& path : playlist_candidates) {
        if (fs::exists(path)) {
            all_channels = parse_m3u_file(path);
            if (!all_channels.empty()) break;
        }
    }

    QQmlApplicationEngine engine;
    ConfigManager config;
    ChannelModel model(all_channels, &config);
    PlayerSettings settings;

    engine.rootContext()->setContextProperty("channelModel", &model);
    engine.rootContext()->setContextProperty("configManager", &config);
    engine.rootContext()->setContextProperty("backend", &settings);

    const QUrl url(QStringLiteral("qrc:/main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated, &app, [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl) QCoreApplication::exit(-1);
    }, Qt::QueuedConnection);

    engine.load(url);
    settings.syncEpg(false);
    return app.exec();
}
#include "main.moc"
