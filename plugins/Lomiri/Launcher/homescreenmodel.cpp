/*
 * Copyright (C) 2026 lexia lim
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 3.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "homescreenmodel.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>
#include <numeric>

HomeScreenBackend *createHomeScreenBackend(QObject *parent); // homescreenbackend.cpp

HomeScreenModel::HomeScreenModel(QObject *parent)
    : QAbstractListModel(parent),
      m_backend(createHomeScreenBackend(this))
{
    init();
}

HomeScreenModel::HomeScreenModel(HomeScreenBackend *backend, QObject *parent)
    : QAbstractListModel(parent),
      m_backend(backend)
{
    m_backend->setParent(this);
    init();
}

HomeScreenModel::~HomeScreenModel() = default;

void HomeScreenModel::init()
{
    connect(m_backend, &HomeScreenBackend::settingsChanged, this, &HomeScreenModel::settingsChanged);
    connect(m_backend, &HomeScreenBackend::layoutChangedExternally, this, &HomeScreenModel::reload);
    connect(m_backend, &HomeScreenBackend::appAdded, this, &HomeScreenModel::onAppAdded);
    connect(m_backend, &HomeScreenBackend::appRemoved, this, &HomeScreenModel::onAppRemoved);
    connect(m_backend, &HomeScreenBackend::appInfoChanged, this, &HomeScreenModel::onAppInfoChanged);
    load();
}

int HomeScreenModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.count();
}

QVariantMap HomeScreenModel::appMap(const QString &appId) const
{
    QString name, icon;
    auto it = m_info.constFind(appId);
    if (it != m_info.constEnd()) {
        name = it->first;
        icon = it->second;
    } else if (m_backend->appInfo(appId, &name, &icon)) {
        m_info.insert(appId, qMakePair(name, icon));
    }
    return QVariantMap{{QStringLiteral("appId"), appId},
                       {QStringLiteral("name"), name},
                       {QStringLiteral("icon"), icon}};
}

QVariant HomeScreenModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.count())
        return QVariant();
    const Entry &e = m_entries.at(index.row());
    switch (role) {
    case RoleAppId:
        return e.appId;
    case RoleName:
        if (e.isFolder())
            return e.folderName;
        return appMap(e.appId).value(QStringLiteral("name"));
    case RoleIcon:
        return e.isFolder() ? QString() : appMap(e.appId).value(QStringLiteral("icon")).toString();
    case RolePage:
        return e.page;
    case RoleRow:
        return e.row;
    case RoleColumn:
        return e.column;
    case RoleIsFolder:
        return e.isFolder();
    case RoleFolderApps: {
        QVariantList apps;
        for (const QString &appId : e.folderApps)
            apps << appMap(appId);
        return apps;
    }
    }
    return QVariant();
}

QHash<int, QByteArray> HomeScreenModel::roleNames() const
{
    return {{RoleAppId, "appId"}, {RoleName, "name"}, {RoleIcon, "icon"},
            {RolePage, "page"}, {RoleRow, "row"}, {RoleColumn, "column"},
            {RoleIsFolder, "isFolder"}, {RoleFolderApps, "folderApps"}};
}

int HomeScreenModel::columns() const { return m_columns; }
int HomeScreenModel::rows() const { return m_rows; }
int HomeScreenModel::pageCount() const { return m_pageCount; }
int HomeScreenModel::count() const { return m_entries.count(); }
bool HomeScreenModel::enabled() const { return m_backend->enabled(); }
bool HomeScreenModel::addNewApps() const { return m_backend->addNewApps(); }

void HomeScreenModel::setColumns(int columns)
{
    columns = qMax(1, columns);
    if (columns == m_columns)
        return;
    m_columns = columns;
    Q_EMIT gridChanged();
    reload();
}

void HomeScreenModel::setRows(int rows)
{
    rows = qMax(1, rows);
    if (rows == m_rows)
        return;
    m_rows = rows;
    Q_EMIT gridChanged();
    reload();
}

void HomeScreenModel::load()
{
    QVector<Entry> entries;
    if (!m_backend->initialized()) {
        // A first home screen: the launcher's pinned apps, in their order.
        for (const QString &appId : m_backend->defaultApps()) {
            if (!m_backend->appInfo(appId, nullptr, nullptr))
                continue;
            Entry e;
            e.appId = appId;
            e.page = -1; // placed by normalize()
            entries << e;
        }
        normalize(entries);
        m_backend->setInitialized();
        setEntries(entries);
        save();
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(m_backend->layout().toUtf8());
    const QJsonArray items = doc.object().value(QStringLiteral("items")).toArray();
    QStringList seen;
    for (const QJsonValue &v : items) {
        const QJsonObject o = v.toObject();
        Entry e;
        e.page = o.value(QStringLiteral("page")).toInt();
        e.row = o.value(QStringLiteral("row")).toInt();
        e.column = o.value(QStringLiteral("column")).toInt();
        if (o.contains(QStringLiteral("folder"))) {
            e.folderName = o.value(QStringLiteral("folder")).toString();
            for (const QJsonValue &a : o.value(QStringLiteral("apps")).toArray()) {
                const QString appId = a.toString();
                // Apps that are gone, or twice on the screen, are dropped.
                if (!appId.isEmpty() && !seen.contains(appId) && m_backend->appInfo(appId, nullptr, nullptr)) {
                    e.folderApps << appId;
                    seen << appId;
                }
            }
            if (e.folderApps.isEmpty())
                continue;
            if (e.folderApps.count() == 1) {
                e.appId = e.folderApps.first();
                e.folderApps.clear();
                e.folderName.clear();
            }
        } else {
            e.appId = o.value(QStringLiteral("appId")).toString();
            if (e.appId.isEmpty() || seen.contains(e.appId) || !m_backend->appInfo(e.appId, nullptr, nullptr))
                continue;
            seen << e.appId;
        }
        entries << e;
    }
    m_savedJson = m_backend->layout();
    normalize(entries);
    setEntries(entries);
}

void HomeScreenModel::reload()
{
    load();
}

void HomeScreenModel::save()
{
    QJsonArray items;
    for (const Entry &e : m_entries) {
        QJsonObject o;
        if (e.isFolder()) {
            o.insert(QStringLiteral("folder"), e.folderName);
            o.insert(QStringLiteral("apps"), QJsonArray::fromStringList(e.folderApps));
        } else {
            o.insert(QStringLiteral("appId"), e.appId);
        }
        o.insert(QStringLiteral("page"), e.page);
        o.insert(QStringLiteral("row"), e.row);
        o.insert(QStringLiteral("column"), e.column);
        items.append(o);
    }
    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("items"), items);
    const QString json = QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
    if (json == m_savedJson)
        return;
    m_savedJson = json;
    m_backend->setLayout(json);
}

int HomeScreenModel::cellIndex(const QVector<Entry> &entries, int page, int row, int column, int except) const
{
    for (int i = 0; i < entries.count(); ++i) {
        if (i == except)
            continue;
        const Entry &e = entries.at(i);
        if (e.page == page && e.row == row && e.column == column)
            return i;
    }
    return -1;
}

bool HomeScreenModel::findFree(const QVector<Entry> &entries, int fromPage, int *page, int *row, int *column) const
{
    int lastPage = 0;
    for (const Entry &e : entries)
        lastPage = qMax(lastPage, e.page);
    for (int p = qMax(0, fromPage); p <= lastPage + 1; ++p) {
        for (int r = 0; r < m_rows; ++r) {
            for (int c = 0; c < m_columns; ++c) {
                if (cellIndex(entries, p, r, c) < 0) {
                    *page = p;
                    *row = r;
                    *column = c;
                    return true;
                }
            }
        }
    }
    return false;
}

void HomeScreenModel::normalize(QVector<Entry> &entries) const
{
    // Entries inside the grid keep their cells (the first one wins a cell);
    // the rest go, in page order, to free cells.
    QVector<int> order(entries.count());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&entries](int a, int b) {
        const Entry &x = entries.at(a), &y = entries.at(b);
        if (x.page != y.page) return x.page < y.page;
        if (x.row != y.row) return x.row < y.row;
        return x.column < y.column;
    });
    QVector<Entry> placed;
    QVector<Entry> homeless;
    for (int i : order) {
        const Entry &e = entries.at(i);
        const bool inside = e.page >= 0 && e.row >= 0 && e.row < m_rows && e.column >= 0 && e.column < m_columns;
        if (inside && cellIndex(placed, e.page, e.row, e.column) < 0)
            placed << e;
        else
            homeless << e;
    }
    for (Entry e : homeless) {
        const int fromPage = qMax(0, e.page);
        findFree(placed, fromPage, &e.page, &e.row, &e.column);
        placed << e;
    }
    // Close up empty pages.
    QList<int> pages;
    for (const Entry &e : placed)
        if (!pages.contains(e.page))
            pages << e.page;
    std::sort(pages.begin(), pages.end());
    for (Entry &e : placed)
        e.page = pages.indexOf(e.page);
    std::stable_sort(placed.begin(), placed.end(), [](const Entry &x, const Entry &y) {
        if (x.page != y.page) return x.page < y.page;
        if (x.row != y.row) return x.row < y.row;
        return x.column < y.column;
    });
    entries = placed;
}

void HomeScreenModel::setEntries(const QVector<Entry> &entries)
{
    const int oldCount = m_entries.count();
    beginResetModel();
    m_entries = entries;
    endResetModel();
    int pages = 1;
    for (const Entry &e : m_entries)
        pages = qMax(pages, e.page + 1);
    if (pages != m_pageCount) {
        m_pageCount = pages;
        Q_EMIT pageCountChanged();
    }
    if (oldCount != m_entries.count())
        Q_EMIT countChanged();
}

QVariantMap HomeScreenModel::get(int index) const
{
    QVariantMap map;
    if (index < 0 || index >= m_entries.count())
        return map;
    const QHash<int, QByteArray> names = roleNames();
    const QModelIndex i = this->index(index);
    for (auto it = names.constBegin(); it != names.constEnd(); ++it)
        map.insert(QString::fromLatin1(it.value()), data(i, it.key()));
    return map;
}

bool HomeScreenModel::contains(const QString &appId) const
{
    for (const Entry &e : m_entries) {
        if (e.appId == appId || e.folderApps.contains(appId))
            return true;
    }
    return false;
}

void HomeScreenModel::addApp(const QString &appId)
{
    if (appId.isEmpty() || contains(appId) || !m_backend->appInfo(appId, nullptr, nullptr))
        return;
    QVector<Entry> entries = m_entries;
    Entry e;
    e.appId = appId;
    findFree(entries, 0, &e.page, &e.row, &e.column);
    entries << e;
    normalize(entries);
    setEntries(entries);
    save();
}

void HomeScreenModel::removeApp(const QString &appId)
{
    for (int i = 0; i < m_entries.count(); ++i) {
        const Entry &e = m_entries.at(i);
        if (e.appId == appId) {
            removeAt(i);
            return;
        }
        if (e.folderApps.contains(appId)) {
            QVector<Entry> entries = m_entries;
            Entry &f = entries[i];
            f.folderApps.removeAll(appId);
            if (f.folderApps.count() == 1) {
                f.appId = f.folderApps.first();
                f.folderApps.clear();
                f.folderName.clear();
            } else if (f.folderApps.isEmpty()) {
                entries.remove(i);
            }
            normalize(entries);
            setEntries(entries);
            save();
            return;
        }
    }
}

void HomeScreenModel::removeAt(int index)
{
    if (index < 0 || index >= m_entries.count())
        return;
    QVector<Entry> entries = m_entries;
    entries.remove(index);
    normalize(entries);
    setEntries(entries);
    save();
}

int HomeScreenModel::indexAt(int page, int row, int column) const
{
    return cellIndex(m_entries, page, row, column);
}

bool HomeScreenModel::moveTo(int index, int page, int row, int column)
{
    if (index < 0 || index >= m_entries.count() || page < 0 || row < 0 || row >= m_rows
            || column < 0 || column >= m_columns)
        return false;
    QVector<Entry> entries = m_entries;
    Entry &source = entries[index];
    if (source.page == page && source.row == row && source.column == column)
        return false;
    const int target = cellIndex(entries, page, row, column, index);
    if (target < 0) {
        source.page = page;
        source.row = row;
        source.column = column;
    } else if (source.isFolder()) {
        // A folder does not go into anything.
        return false;
    } else {
        Entry &t = entries[target];
        if (t.isFolder()) {
            t.folderApps << source.appId;
        } else {
            t.folderApps = QStringList{t.appId, source.appId};
            t.folderName = QString();
            t.appId.clear();
        }
        entries.remove(index);
    }
    normalize(entries);
    setEntries(entries);
    save();
    return true;
}

void HomeScreenModel::renameFolder(int index, const QString &name)
{
    if (index < 0 || index >= m_entries.count() || !m_entries.at(index).isFolder())
        return;
    if (m_entries.at(index).folderName == name)
        return;
    m_entries[index].folderName = name;
    Q_EMIT dataChanged(this->index(index), this->index(index), {RoleName});
    save();
}

void HomeScreenModel::removeFromFolder(int index, const QString &appId)
{
    if (index < 0 || index >= m_entries.count() || !m_entries.at(index).folderApps.contains(appId))
        return;
    QVector<Entry> entries = m_entries;
    Entry &f = entries[index];
    f.folderApps.removeAll(appId);
    const int folderPage = f.page;
    if (f.folderApps.count() == 1) {
        f.appId = f.folderApps.first();
        f.folderApps.clear();
        f.folderName.clear();
    }
    Entry e;
    e.appId = appId;
    findFree(entries, folderPage, &e.page, &e.row, &e.column);
    entries << e;
    normalize(entries);
    setEntries(entries);
    save();
}

void HomeScreenModel::onAppAdded(const QString &appId)
{
    if (m_backend->addNewApps())
        addApp(appId);
}

void HomeScreenModel::onAppRemoved(const QString &appId)
{
    m_info.remove(appId);
    removeApp(appId);
}

void HomeScreenModel::onAppInfoChanged(const QString &appId)
{
    m_info.remove(appId);
    for (int i = 0; i < m_entries.count(); ++i) {
        const Entry &e = m_entries.at(i);
        if (e.appId == appId || e.folderApps.contains(appId))
            Q_EMIT dataChanged(index(i), index(i), {RoleName, RoleIcon, RoleFolderApps});
    }
}
