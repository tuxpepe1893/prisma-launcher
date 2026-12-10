// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prisma Launcher - Fork of Prism Launcher
 *  Copyright (C) 2026 Prisma Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

#include "minecraft/auth/AccountData.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"
#include "minecraft/auth/Parsers.h"

namespace {

QJsonObject makeValidMsaAccountJson(bool ownsMinecraft, const QString& accessToken = QStringLiteral("ygg-access-token"))
{
    QJsonObject skin{
        { QStringLiteral("id"), QStringLiteral("skin-1") },
        { QStringLiteral("url"), QStringLiteral("https://textures.minecraft.net/texture/abc") },
        { QStringLiteral("variant"), QStringLiteral("classic") },
    };
    QJsonObject profile{
        { QStringLiteral("id"), QStringLiteral("069a79f444e94726a5befca90e38aaf5") },
        { QStringLiteral("name"), QStringLiteral("Alex") },
        { QStringLiteral("skin"), skin },
        { QStringLiteral("capes"), QJsonArray{} },
    };
    QJsonObject ygg{
        { QStringLiteral("token"), accessToken },
    };
    QJsonObject entitlement{
        { QStringLiteral("ownsMinecraft"), ownsMinecraft },
        { QStringLiteral("canPlayMinecraft"), ownsMinecraft },
    };

    return QJsonObject{
        { QStringLiteral("type"), QStringLiteral("MSA") },
        { QStringLiteral("msa-client-id"), QStringLiteral("c36a9fb6-4f2a-41ff-90bd-ae7cc92031eb") },
        { QStringLiteral("ygg"), ygg },
        { QStringLiteral("profile"), profile },
        { QStringLiteral("entitlement"), entitlement },
    };
}

}  // namespace

class AccountAuthTest : public QObject {
    Q_OBJECT
   private slots:
    void test_resumeStateRejectsOfflineAndMissingEntitlement()
    {
        AccountData offlineData;
        QJsonObject offlineJson{
            { QStringLiteral("type"), QStringLiteral("Offline") },
            { QStringLiteral("profile"), makeValidMsaAccountJson(true).value(QStringLiteral("profile")) },
        };
        QVERIFY(!offlineData.resumeStateFromV3(offlineJson));

        QJsonObject missingEntitlement = makeValidMsaAccountJson(true);
        missingEntitlement.remove(QStringLiteral("entitlement"));
        AccountData noEntData;
        QVERIFY(noEntData.resumeStateFromV3(missingEntitlement));
        QVERIFY(!noEntData.minecraftEntitlement.ownsMinecraft);
        QCOMPARE(noEntData.minecraftEntitlement.validity, Validity::None);

        AccountData validData;
        QVERIFY(validData.resumeStateFromV3(makeValidMsaAccountJson(true)));
        QCOMPARE(validData.type, AccountType::MSA);
        QVERIFY(validData.minecraftEntitlement.ownsMinecraft);
        QCOMPARE(validData.accessToken(), QStringLiteral("ygg-access-token"));
    }

    void test_accountListRejectsOfflineAndNonOwningAccounts()
    {
        AccountList list;

        auto offline = MinecraftAccount::createOffline(QStringLiteral("OfflinePlayer"));
        QVERIFY(!offline->ownsMinecraft());
        QVERIFY(!offline->isAuthenticatedOwner());
        list.addAccount(offline);
        QCOMPARE(list.count(), 0);

        auto nonOwning = MinecraftAccount::loadFromJsonV3(makeValidMsaAccountJson(false));
        QVERIFY(nonOwning != nullptr);
        QVERIFY(!nonOwning->ownsMinecraft());
        list.addAccount(nonOwning);
        QCOMPARE(list.count(), 0);

        auto noToken = MinecraftAccount::loadFromJsonV3(makeValidMsaAccountJson(true, QString()));
        QVERIFY(noToken != nullptr);
        QVERIFY(!noToken->ownsMinecraft());
        list.addAccount(noToken);
        QCOMPARE(list.count(), 0);

        auto valid = MinecraftAccount::loadFromJsonV3(makeValidMsaAccountJson(true));
        QVERIFY(valid != nullptr);
        QVERIFY(valid->ownsMinecraft());
        QVERIFY(valid->isAuthenticatedOwner());
        list.addAccount(valid);
        QCOMPARE(list.count(), 1);
        QVERIFY(list.anyAccountIsValid());

        valid->accountData()->accountState = AccountState::Expired;
        QVERIFY(!valid->isAuthenticatedOwner());
        QVERIFY(!list.anyAccountIsValid());

        valid->accountData()->accountState = AccountState::Offline;
        QVERIFY(!valid->isAuthenticatedOwner());
        QVERIFY(!list.anyAccountIsValid());

        valid->accountData()->accountState = AccountState::Online;
        QVERIFY(valid->isAuthenticatedOwner());
        QVERIFY(list.anyAccountIsValid());
    }

    void test_loadV3FiltersOutOfflineAndNonOwningAccounts()
    {
        QJsonArray arr{
            QJsonObject{
                { QStringLiteral("type"), QStringLiteral("Offline") },
                { QStringLiteral("profile"), makeValidMsaAccountJson(true).value(QStringLiteral("profile")) },
            },
            makeValidMsaAccountJson(false),
            makeValidMsaAccountJson(true),
        };
        QJsonObject root{
            { QStringLiteral("formatVersion"), 3 },
            { QStringLiteral("accounts"), arr },
        };

        AccountList list;
        QVERIFY(list.loadV3(root));
        QCOMPARE(list.count(), 1);
        QVERIFY(list.anyAccountIsValid());
    }

    void test_parseMinecraftEntitlements()
    {
        MinecraftEntitlement owned;
        QVERIFY(Parsers::parseMinecraftEntitlements(
            R"({"items":[{"name":"product_minecraft"},{"name":"game_minecraft"}]})", owned));
        QVERIFY(owned.ownsMinecraft);
        QVERIFY(owned.canPlayMinecraft);

        MinecraftEntitlement unowned;
        QVERIFY(Parsers::parseMinecraftEntitlements(R"({"items":[]})", unowned));
        QVERIFY(!unowned.ownsMinecraft);
        QVERIFY(!unowned.canPlayMinecraft);
    }
};

QTEST_GUILESS_MAIN(AccountAuthTest)
#include "AccountAuth_test.moc"
