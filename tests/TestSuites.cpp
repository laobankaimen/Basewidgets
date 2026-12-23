#include "TestSuites.h"
int runTypographyTests();
int runCoreTests();
int runInputsTests();
int runContainersTests();
int runDialogsTests();
int runViewsTests();
int runChartsTests();
int runGaugesTests();
int runAcousticsTests();
namespace bwtests {
QStringList suiteNames() { return {"Typography","Core","Inputs","Containers","Dialogs","Views","Charts","Gauges","Acoustics"}; }
int runSuites(const QStringList& names) {
    const auto selected=names.isEmpty()?suiteNames():names;
    for(const auto& name:selected)if(!suiteNames().contains(name))return 2;
    bool failed=false;
    if(selected.contains("Typography"))failed=(runTypographyTests()!=0)||failed;
    if(selected.contains("Core"))failed=(runCoreTests()!=0)||failed;
    if(selected.contains("Inputs"))failed=(runInputsTests()!=0)||failed;
    if(selected.contains("Containers"))failed=(runContainersTests()!=0)||failed;
    if(selected.contains("Dialogs"))failed=(runDialogsTests()!=0)||failed;
    if(selected.contains("Views"))failed=(runViewsTests()!=0)||failed;
    if(selected.contains("Charts"))failed=(runChartsTests()!=0)||failed;
    if(selected.contains("Gauges"))failed=(runGaugesTests()!=0)||failed;
    if(selected.contains("Acoustics"))failed=(runAcousticsTests()!=0)||failed;
    return failed?1:0;
}
}
