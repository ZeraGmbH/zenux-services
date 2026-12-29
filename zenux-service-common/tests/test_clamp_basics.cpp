#include "test_clamp_basics.h"
#include "clamptypebasics.h"
#include <testloghelpers.h>
#include <QJsonArray>
#include <QJsonObject>
#include <QTest>

QTEST_MAIN(test_clamp_basics);

void test_clamp_basics::clampOnlyTypeDetection()
{
    QJsonArray clampOnlyTypes;
    QJsonArray notClampOnlyTypes;
    for (int clampType = -1; clampType <= ClampTypeBasics::anzCL; ++clampType) {
        QJsonObject clampInfo;
        clampInfo["typeNum"] = clampType;
        clampInfo["typeName"] = ClampTypeBasics::getClampTypeName(clampType);
        if (ClampTypeBasics::isClampOnly(clampType))
            clampOnlyTypes.append(clampInfo);
        else
            notClampOnlyTypes.append(clampInfo);
    }

    QJsonObject result;
    result["ClampOnly"] = clampOnlyTypes;
    result["Other"] = notClampOnlyTypes;
    QString dumped = TestLogHelpers::dump(result);
    QVERIFY(TestLogHelpers::compareAndLogOnDiffJsonSrc("clamp-only.json", dumped, TEST_SRC_DIR));
}
