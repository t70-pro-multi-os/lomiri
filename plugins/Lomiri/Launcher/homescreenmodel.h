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

#ifndef HOMESCREENMODEL_H
#define HOMESCREENMODEL_H

#include <QAbstractListModel>
#include <QHash>
#include <QPair>
#include <QStringList>
#include <QVector>

/* Where the home screen keeps its layout and learns about apps. The real one
 * (homescreenbackend.cpp) uses the com.lomiri.Shell.HomeScreen GSettings
 * schema, the launcher's pinned apps and lomiri-app-launch; tests give the
 * model one of their own. */
class HomeScreenBackend: public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;

    virtual bool enabled() const = 0;
    virtual bool addNewApps() const = 0;
    virtual QString layout() const = 0;
    virtual void setLayout(const QString &json) = 0;
    // The first time the home screen is shown it gets these apps (the
    // launcher's pinned ones), as a new Android home screen gets a few.
    virtual bool initialized() const = 0;
    virtual void setInitialized() = 0;
    virtual QStringList defaultApps() const = 0;
    // False when the app is not installed (any more).
    virtual bool appInfo(const QString &appId, QString *name, QString *icon) const = 0;

Q_SIGNALS:
    void settingsChanged();        // enabled or addNewApps
    void layoutChangedExternally();
    void appAdded(const QString &appId);
    void appRemoved(const QString &appId);
    void appInfoChanged(const QString &appId);
};

/* The apps and folders on the home screen, each in a cell of a grid of
 * pages: a JSON list of {appId, page, row, column} and
 * {folder, apps, page, row, column} in GSettings. QML sets the grid size for
 * the screen; entries outside it move to the first free cells. */
class HomeScreenModel: public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int columns READ columns WRITE setColumns NOTIFY gridChanged)
    Q_PROPERTY(int rows READ rows WRITE setRows NOTIFY gridChanged)
    Q_PROPERTY(int pageCount READ pageCount NOTIFY pageCountChanged)
    Q_PROPERTY(bool enabled READ enabled NOTIFY settingsChanged)
    Q_PROPERTY(bool addNewApps READ addNewApps NOTIFY settingsChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        RoleAppId = Qt::UserRole + 1,
        RoleName,
        RoleIcon,
        RolePage,
        RoleRow,
        RoleColumn,
        RoleIsFolder,
        RoleFolderApps,
    };
    Q_ENUM(Roles)

    explicit HomeScreenModel(QObject *parent = nullptr);
    // Takes ownership of the backend.
    explicit HomeScreenModel(HomeScreenBackend *backend, QObject *parent = nullptr);
    ~HomeScreenModel() override;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int columns() const;
    void setColumns(int columns);
    int rows() const;
    void setRows(int rows);
    int pageCount() const;
    int count() const;
    bool enabled() const;
    bool addNewApps() const;

    // The entry's roles as a map (empty for a bad index).
    Q_INVOKABLE QVariantMap get(int index) const;
    // Is the app on the home screen, on a page or in a folder?
    Q_INVOKABLE bool contains(const QString &appId) const;
    // Puts the app in the first free cell (a new page when all are full).
    Q_INVOKABLE void addApp(const QString &appId);
    // Takes the app off the home screen, from a folder too.
    Q_INVOKABLE void removeApp(const QString &appId);
    Q_INVOKABLE void removeAt(int index);
    // The entry in a cell, or -1.
    Q_INVOKABLE int indexAt(int page, int row, int column) const;
    // Moves the entry to a cell. Dropped on an app, an app makes a folder of
    // both; dropped on a folder it joins it. False when nothing changed.
    Q_INVOKABLE bool moveTo(int index, int page, int row, int column);
    Q_INVOKABLE void renameFolder(int index, const QString &name);
    // Takes the app out of the folder to the first free cell; a folder left
    // with one app becomes that app.
    Q_INVOKABLE void removeFromFolder(int index, const QString &appId);

Q_SIGNALS:
    void gridChanged();
    void pageCountChanged();
    void countChanged();
    void settingsChanged();

private:
    struct Entry {
        QString appId;          // an app, or empty for a folder
        QString folderName;
        QStringList folderApps;
        int page = 0;
        int row = 0;
        int column = 0;
        bool isFolder() const { return appId.isEmpty(); }
    };

    void init();
    void load();
    void save();
    void reload();
    // Entries outside the grid or on a taken cell go to free cells; empty
    // pages between others are closed up.
    void normalize(QVector<Entry> &entries) const;
    bool findFree(const QVector<Entry> &entries, int fromPage, int *page, int *row, int *column) const;
    int cellIndex(const QVector<Entry> &entries, int page, int row, int column, int except = -1) const;
    QVariantMap appMap(const QString &appId) const;
    void setEntries(const QVector<Entry> &entries);
    void onAppAdded(const QString &appId);
    void onAppRemoved(const QString &appId);
    void onAppInfoChanged(const QString &appId);

    HomeScreenBackend *m_backend;
    QVector<Entry> m_entries;
    int m_columns = 4;
    int m_rows = 5;
    int m_pageCount = 1;
    QString m_savedJson;
    mutable QHash<QString, QPair<QString, QString>> m_info;
};

#endif // HOMESCREENMODEL_H
