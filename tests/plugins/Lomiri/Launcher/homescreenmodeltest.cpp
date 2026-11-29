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
#include <QSignalSpy>
#include <QtTest>

class FakeBackend: public HomeScreenBackend
{
public:
    using HomeScreenBackend::HomeScreenBackend;

    bool enabled() const override { return true; }
    bool addNewApps() const override { return m_addNew; }
    QString layout() const override { return m_layout; }
    void setLayout(const QString &json) override { m_layout = json; m_saves++; }
    bool initialized() const override { return m_initialized; }
    void setInitialized() override { m_initialized = true; }
    QStringList defaultApps() const override { return m_defaults; }
    bool appInfo(const QString &appId, QString *name, QString *icon) const override
    {
        if (!m_installed.contains(appId))
            return false;
        if (name) *name = QStringLiteral("Name ") + appId;
        if (icon) *icon = QStringLiteral("/icons/") + appId + QStringLiteral(".png");
        return true;
    }

    void install(const QString &appId) { m_installed << appId; Q_EMIT appAdded(appId); }
    void uninstall(const QString &appId) { m_installed.removeAll(appId); Q_EMIT appRemoved(appId); }

    QString m_layout;
    bool m_initialized = true;
    bool m_addNew = false;
    int m_saves = 0;
    QStringList m_defaults;
    QStringList m_installed{QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c"),
                            QStringLiteral("d"), QStringLiteral("e"), QStringLiteral("f")};
};

// The model's default backend (homescreenbackend.cpp in the plugin).
HomeScreenBackend *createHomeScreenBackend(QObject *parent)
{
    return new FakeBackend(parent);
}

class HomeScreenModelTest: public QObject
{
    Q_OBJECT

    static QString layoutOf(const QVariantList &items)
    {
        QJsonObject root;
        root.insert(QStringLiteral("version"), 1);
        root.insert(QStringLiteral("items"), QJsonArray::fromVariantList(items));
        return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
    }
    static QVariantMap app(const QString &appId, int page, int row, int column)
    {
        return {{QStringLiteral("appId"), appId}, {QStringLiteral("page"), page},
                {QStringLiteral("row"), row}, {QStringLiteral("column"), column}};
    }
    static QString cell(HomeScreenModel &m, int i)
    {
        const QVariantMap e = m.get(i);
        return QStringLiteral("%1@%2,%3,%4").arg(e.value("isFolder").toBool() ? QStringLiteral("folder")
                                                                              : e.value("appId").toString())
                .arg(e.value("page").toInt()).arg(e.value("row").toInt()).arg(e.value("column").toInt());
    }
    static QStringList cells(HomeScreenModel &m)
    {
        QStringList out;
        for (int i = 0; i < m.rowCount(); ++i)
            out << cell(m, i);
        return out;
    }
    static HomeScreenModel *make(FakeBackend *backend, int columns = 3, int rows = 2)
    {
        auto *m = new HomeScreenModel(backend);
        m->setColumns(columns);
        m->setRows(rows);
        return m;
    }

private Q_SLOTS:
    void firstHomeScreenGetsDefaults()
    {
        auto *b = new FakeBackend;
        b->m_initialized = false;
        b->m_defaults = QStringList{QStringLiteral("a"), QStringLiteral("gone"), QStringLiteral("b")};
        HomeScreenModel m(b);
        QVERIFY(b->m_initialized);
        QCOMPARE(m.rowCount(), 2);
        QVERIFY(m.contains(QStringLiteral("a")));
        QVERIFY(!m.contains(QStringLiteral("gone")));
        QVERIFY(b->m_layout.contains(QStringLiteral("\"appId\":\"b\"")));
    }

    void loadsLayoutAndDropsUninstalledAndDuplicates()
    {
        auto *b = new FakeBackend;
        b->m_layout = layoutOf({app("a", 0, 0, 0), app("x", 0, 0, 1), app("a", 0, 1, 1), app("b", 0, 1, 2)});
        QScopedPointer<HomeScreenModel> m(make(b));
        QCOMPARE(cells(*m), QStringList({"a@0,0,0", "b@0,1,2"}));
        QCOMPARE(m->get(0).value("name").toString(), QStringLiteral("Name a"));
        QCOMPARE(m->get(0).value("icon").toString(), QStringLiteral("/icons/a.png"));
    }

    void addFillsFirstFreeCellThenNewPage()
    {
        auto *b = new FakeBackend;
        QScopedPointer<HomeScreenModel> m(make(b, 2, 1));
        QSignalSpy pages(m.data(), &HomeScreenModel::pageCountChanged);
        m->addApp(QStringLiteral("a"));
        m->addApp(QStringLiteral("b"));
        m->addApp(QStringLiteral("a")); // already there
        m->addApp(QStringLiteral("nope")); // not installed
        QCOMPARE(m->pageCount(), 1);
        m->addApp(QStringLiteral("c"));
        QCOMPARE(cells(*m), QStringList({"a@0,0,0", "b@0,0,1", "c@1,0,0"}));
        QCOMPARE(m->pageCount(), 2);
        QCOMPARE(pages.count(), 1);
        QVERIFY(b->m_layout.contains(QStringLiteral("\"appId\":\"c\"")));
    }

    void entriesOutsideTheGridMoveToFreeCells()
    {
        auto *b = new FakeBackend;
        b->m_layout = layoutOf({app("a", 0, 0, 0), app("b", 0, 4, 7), app("c", 0, 0, 0)});
        QScopedPointer<HomeScreenModel> m(make(b, 2, 2));
        QCOMPARE(cells(*m), QStringList({"a@0,0,0", "c@0,0,1", "b@0,1,0"}));
        // A smaller grid (rotation) moves them again; a larger one keeps them.
        m->setColumns(1);
        m->setRows(1);
        QCOMPARE(m->pageCount(), 3);
    }

    void emptyPagesCloseUp()
    {
        auto *b = new FakeBackend;
        b->m_layout = layoutOf({app("a", 0, 0, 0), app("b", 3, 0, 0)});
        QScopedPointer<HomeScreenModel> m(make(b));
        QCOMPARE(cells(*m), QStringList({"a@0,0,0", "b@1,0,0"}));
        m->removeApp(QStringLiteral("a"));
        QCOMPARE(cells(*m), QStringList({"b@0,0,0"}));
    }

    void moveToFreeCellAndAnotherPage()
    {
        auto *b = new FakeBackend;
        b->m_layout = layoutOf({app("a", 0, 0, 0), app("b", 0, 0, 1)});
        QScopedPointer<HomeScreenModel> m(make(b));
        QVERIFY(m->moveTo(0, 0, 1, 2));
        QCOMPARE(cells(*m), QStringList({"b@0,0,1", "a@0,1,2"}));
        QVERIFY(!m->moveTo(0, 0, 0, 1)); // the same cell
        QVERIFY(!m->moveTo(0, 0, 5, 0)); // outside the grid
        // The empty page past the last, while dragging.
        QVERIFY(m->moveTo(m->indexAt(0, 1, 2), 1, 0, 0));
        QCOMPARE(m->pageCount(), 2);
        QCOMPARE(m->indexAt(1, 0, 0), 1);
    }

    void dropOnAppMakesFolderAndOnFolderJoins()
    {
        auto *b = new FakeBackend;
        b->m_layout = layoutOf({app("a", 0, 0, 0), app("b", 0, 0, 1), app("c", 0, 0, 2)});
        QScopedPointer<HomeScreenModel> m(make(b));
        QVERIFY(m->moveTo(1, 0, 0, 0)); // b onto a
        QCOMPARE(cells(*m), QStringList({"folder@0,0,0", "c@0,0,2"}));
        QVERIFY(m->contains(QStringLiteral("b")));
        QVERIFY(m->moveTo(1, 0, 0, 0)); // c onto the folder
        QCOMPARE(m->rowCount(), 1);
        const QVariantList apps = m->get(0).value("folderApps").toList();
        QCOMPARE(apps.count(), 3);
        QCOMPARE(apps.at(2).toMap().value("appId").toString(), QStringLiteral("c"));
        QCOMPARE(apps.at(2).toMap().value("name").toString(), QStringLiteral("Name c"));

        m->renameFolder(0, QStringLiteral("Games"));
        QCOMPARE(m->get(0).value("name").toString(), QStringLiteral("Games"));
        QVERIFY(b->m_layout.contains(QStringLiteral("\"folder\":\"Games\"")));

        // A folder goes into nothing.
        m->addApp(QStringLiteral("d"));
        QVERIFY(!m->moveTo(0, 0, 0, 1));
    }

    void folderOfOneBecomesTheApp()
    {
        auto *b = new FakeBackend;
        b->m_layout = layoutOf({app("a", 0, 0, 0), app("b", 0, 0, 1)});
        QScopedPointer<HomeScreenModel> m(make(b));
        m->moveTo(1, 0, 0, 0);
        m->removeFromFolder(0, QStringLiteral("a"));
        QCOMPARE(cells(*m), QStringList({"b@0,0,0", "a@0,0,1"}));

        m->moveTo(1, 0, 0, 0);
        m->removeApp(QStringLiteral("b"));
        QCOMPARE(cells(*m), QStringList({"a@0,0,0"}));
    }

    void installedAndUninstalledApps()
    {
        auto *b = new FakeBackend;
        b->m_layout = layoutOf({app("a", 0, 0, 0), app("b", 0, 0, 1)});
        QScopedPointer<HomeScreenModel> m(make(b));
        m->moveTo(1, 0, 0, 0); // a folder of a and b
        b->uninstall(QStringLiteral("a"));
        QCOMPARE(cells(*m), QStringList({"b@0,0,0"}));

        b->install(QStringLiteral("g"));
        QVERIFY(!m->contains(QStringLiteral("g")));
        b->m_addNew = true;
        b->install(QStringLiteral("h"));
        QVERIFY(m->contains(QStringLiteral("h")));
    }

    void externalLayoutChangeReloads()
    {
        auto *b = new FakeBackend;
        QScopedPointer<HomeScreenModel> m(make(b));
        b->m_layout = layoutOf({app("e", 0, 1, 1)});
        Q_EMIT b->layoutChangedExternally();
        QCOMPARE(cells(*m), QStringList({"e@0,1,1"}));
        const int saves = b->m_saves;
        m->setColumns(3); // unchanged
        QCOMPARE(b->m_saves, saves);
    }
};

QTEST_GUILESS_MAIN(HomeScreenModelTest)
#include "homescreenmodeltest.moc"
