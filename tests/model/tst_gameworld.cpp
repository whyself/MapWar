#include <QtTest/QtTest>

class GameWorldTest : public QObject
{
    Q_OBJECT

private slots:
    void projectSkeletonCompiles()
    {
        QVERIFY(true);
    }
};

QTEST_MAIN(GameWorldTest)
#include "tst_gameworld.moc"
