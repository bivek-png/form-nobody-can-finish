param([switch]$RequirePackage)
. "$PSScriptRoot/common.ps1"
$required = @('FormNobodyCanFinish.uproject','Content/Maps/L_MainOffice.umap','Content/Materials/M_OfficePaint.uasset','Data/cases.json','Config/DefaultEngine.ini')
foreach ($path in $required) {
    $item = Get-Item (Join-Path $ProjectRoot $path)
    if (!$item.Length) { throw "$path is empty." }
}
$data = Get-Content (Join-Path $ProjectRoot 'Data/cases.json') -Raw | ConvertFrom-Json
if ($data.version -ne 1 -or $data.cases.Count -ne 5 -or $data.cases[3].caseId -ne 'keyboard') { throw 'Expected schema version 1 with five cases and Case 4 keyboard audit.' }
$ids = @{}
$caseIds = @{}
foreach ($case in $data.cases) {
    if (!$case.caseId -or $caseIds[$case.caseId] -or !$case.title -or !$case.storyIntro -or !$case.success -or !$case.lesson -or $case.issues.Count -lt 3) { throw "Invalid case $($case.caseId)." }
    $caseIds[$case.caseId] = $true
    foreach ($issue in $case.issues) {
        if (!$issue.issueId -or $ids[$issue.issueId] -or !$issue.field -or !$issue.broken -or !$issue.evidence -or !$issue.category) { throw "Invalid issue $($issue.issueId)." }
        $ids[$issue.issueId] = $true
        $options = $issue.options
        if (($options.optionId | Sort-Object -Unique).Count -ne $options.Count -or $options.Count -lt 2 -or $issue.correctOptionId -notin $options.optionId) { throw "Invalid options for $($issue.issueId)." }
        foreach ($option in $options) { if (!$option.displayLabel -or !$option.explanation) { throw 'Incomplete repair option.' } }
    }
}
Write-Output "PASS: project and map present, five unique cases and $($ids.Count) unique repair issues with valid alternatives and solution references."
if ($RequirePackage) {
    $exe = Get-Item (Join-Path $ProjectRoot 'Builds/Windows/Windows/FormNobodyCanFinish.exe')
    if (!$exe.Length) { throw 'The executable is empty.' }
    $pak = Get-ChildItem (Split-Path $exe.FullName) -Recurse -Filter '*.pak'
    if (!$pak) { throw 'No cooked archive found.' }
    Write-Output 'PASS: executable and cooked archive present.'
}
