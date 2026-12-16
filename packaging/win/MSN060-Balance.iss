; MSN060 Balance — Windows インストーラー（Inno Setup 6）
; GitHub Actions から:  iscc /DMyAppVersion=<ver> packaging\win\MSN060-Balance.iss
; AppId は製品ごとに固定。更新で変えない
#define MyAppName "MSN060 Balance"
#define BaseName "MSN060-Balance"
#define Target "MixBalanceLab"
#define AppGuid "{{080BF083-B602-47DC-A45B-30E5C9C87025}"
#define SupportURL "https://github.com/kazufumi01/MixBalanceLab/issues"
#include "common.iss"
