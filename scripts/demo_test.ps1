param(
    [string]$ExePath = ""
)

$Utf8NoBom = New-Object System.Text.UTF8Encoding -ArgumentList $false
[Console]::OutputEncoding = $Utf8NoBom
$OutputEncoding = $Utf8NoBom

# 脚本位于 scripts/ 下，项目根目录是其上一级
$ScriptRootDir = Split-Path -Parent $PSScriptRoot
$DefaultExeRelative = "bank-system-project\x64\Debug\bank-system-project.exe"
$DisplayExePath = $ExePath

if ([string]::IsNullOrWhiteSpace($ExePath)) {
    $ExePath = Join-Path -Path $ScriptRootDir -ChildPath $DefaultExeRelative
    $DisplayExePath = $DefaultExeRelative
}

if (-not (Test-Path -LiteralPath $ExePath -PathType Leaf)) {
    Write-Host "[ERROR] 找不到可执行文件：$DisplayExePath" -ForegroundColor Red
    Write-Host "请先在 Visual Studio 或 VSCode 中编译项目。" -ForegroundColor Yellow
    exit 2
}

$script:ResolvedExePath = (Resolve-Path -LiteralPath $ExePath).ProviderPath
$script:Total = 0
$script:Passed = 0
$script:Failed = 0
$script:Skipped = 0

function Get-OutputLines {
    param([string]$Output)

    if ($null -eq $Output -or $Output.Length -eq 0) {
        return @()
    }

    $normalized = $Output -replace "`r`n", "`n"
    $normalized = $normalized -replace "`r", "`n"
    $normalized = $normalized.TrimEnd("`n")
    if ($normalized.Length -eq 0) {
        return @()
    }

    return @($normalized -split "`n")
}

function Assert-Contains {
    param(
        [string]$Output,
        [string]$Text
    )

    if ($null -eq $Output) {
        $Output = ""
    }
    return $Output.IndexOf($Text, [System.StringComparison]::Ordinal) -ge 0
}

function Assert-NotContains {
    param(
        [string]$Output,
        [string]$Text
    )

    if ($null -eq $Output) {
        $Output = ""
    }
    return $Output.IndexOf($Text, [System.StringComparison]::Ordinal) -lt 0
}

function Assert-ContainsLine {
    param(
        [string]$Output,
        [string]$Line
    )

    $lines = @(Get-OutputLines -Output $Output)
    return $lines -contains $Line
}

function Assert-OutputEquals {
    param(
        [string]$Output,
        [string[]]$ExpectedLines
    )

    $actualLines = @(Get-OutputLines -Output $Output)
    if ($actualLines.Count -ne $ExpectedLines.Count) {
        return $false
    }

    for ($i = 0; $i -lt $ExpectedLines.Count; $i++) {
        if ($actualLines[$i] -ne $ExpectedLines[$i]) {
            return $false
        }
    }

    return $true
}

function Get-MismatchReason {
    param(
        [string]$Output,
        [string[]]$ExpectedLines
    )

    $actualLines = @(Get-OutputLines -Output $Output)
    if ($actualLines.Count -ne $ExpectedLines.Count) {
        return "预期输出 $($ExpectedLines.Count) 行，实际输出 $($actualLines.Count) 行。请检查命令顺序、权限状态或业务逻辑。"
    }

    for ($i = 0; $i -lt $ExpectedLines.Count; $i++) {
        if ($actualLines[$i] -ne $ExpectedLines[$i]) {
            return "第 $($i + 1) 行不一致。预期：'$($ExpectedLines[$i])'，实际：'$($actualLines[$i])'。"
        }
    }

    return "预期输出与实际输出不一致。"
}

function Write-ModuleTitle {
    param([string]$Title)

    Write-Host ""
    Write-Host "============================================================" -ForegroundColor Cyan
    Write-Host "[MODULE] $Title" -ForegroundColor Cyan
    Write-Host "============================================================" -ForegroundColor Cyan
}

function Write-TestTitle {
    param([string]$Title)

    Write-Host ""
    Write-Host "[TEST] $Title" -ForegroundColor Cyan
}

function Write-Pass {
    param([string]$Name)

    $script:Passed++
    Write-Host "[PASS] $Name 通过。" -ForegroundColor Green
}

function Write-Fail {
    param(
        [string]$Name,
        [string]$Reason
    )

    $script:Failed++
    Write-Host "[FAIL] $Name 失败。" -ForegroundColor Red
    Write-Host "[REASON] $Reason" -ForegroundColor Red
}

function Write-Skip {
    param(
        [string]$Name,
        [string]$Reason
    )

    $script:Total++
    $script:Skipped++
    Write-Host "[SKIP] $Name" -ForegroundColor Yellow
    Write-Host "[REASON] $Reason" -ForegroundColor Yellow
}

function Write-ColoredLines {
    param(
        [string[]]$Lines,
        [ConsoleColor]$Color = [ConsoleColor]::DarkGray
    )

    if ($Lines.Count -eq 0) {
        Write-Host "<empty>" -ForegroundColor $Color
        return
    }

    foreach ($line in $Lines) {
        Write-Host $line -ForegroundColor $Color
    }
}

function Run-BankSession {
    param([string[]]$Commands)

    $inputText = ($Commands -join "`n") + "`n"
    $rawOutput = $inputText | & $script:ResolvedExePath 2>&1
    if ($null -eq $rawOutput) {
        return ""
    }

    return (@($rawOutput) | ForEach-Object { $_.ToString() }) -join "`n"
}

function Run-BankCase {
    param(
        [string]$Name,
        [string[]]$Commands,
        [string]$Expected,
        [string[]]$ExpectedOutput = $null,
        [scriptblock]$Check = $null,
        [string]$FailureReason = "预期输出与实际输出不一致。请检查命令格式、测试顺序或源码逻辑。"
    )

    $script:Total++
    Write-TestTitle -Title $Name

    Write-Host "[INPUT]" -ForegroundColor DarkGray
    Write-ColoredLines -Lines $Commands -Color DarkGray

    $output = Run-BankSession -Commands $Commands
    $outputLines = @(Get-OutputLines -Output $output)

    Write-Host "[OUTPUT]" -ForegroundColor DarkGray
    Write-ColoredLines -Lines $outputLines -Color DarkGray


    Write-Host "[EXPECTED]" -ForegroundColor DarkGray
    Write-Host $Expected -ForegroundColor DarkGray


    $passed = $true
    $reason = $FailureReason

    if ($null -ne $ExpectedOutput) {
        $passed = Assert-OutputEquals -Output $output -ExpectedLines $ExpectedOutput
        if (-not $passed) {
            $reason = Get-MismatchReason -Output $output -ExpectedLines $ExpectedOutput
        }
    }

    if ($passed -and $null -ne $Check) {
        try {
            $passed = [bool](& $Check $output)
        }
        catch {
            $passed = $false
            $reason = "自定义检查发生异常：$($_.Exception.Message)"
        }
    }

    if ($passed) {
        Write-Pass -Name $Name
    }
    else {
        Write-Fail -Name $Name -Reason $reason
    }

    return $output
}

function Test-CommandSupported {
    param(
        [string]$FeatureName,
        [string[]]$ProbeCommands,
        [scriptblock]$Check
    )

    Write-Host ""
    Write-Host "[EXTENSION CHECK] 检测$FeatureName……" -ForegroundColor Cyan
    Write-Host "[PROBE INPUT]" -ForegroundColor DarkGray
    Write-ColoredLines -Lines $ProbeCommands -Color DarkGray

    $output = Run-BankSession -Commands $ProbeCommands
    $outputLines = @(Get-OutputLines -Output $output)

    Write-Host "[PROBE OUTPUT]" -ForegroundColor DarkGray
    Write-ColoredLines -Lines $outputLines -Color DarkGray

    $supported = $false
    try {
        $supported = [bool](& $Check $output)
    }
    catch {
        $supported = $false
    }

    if ($supported) {
        Write-Host "[PASS] 已检测到$FeatureName。" -ForegroundColor Green
    }
    else {
        Write-Host "[SKIP] 未检测到$FeatureName。" -ForegroundColor Yellow
    }

    return $supported
}

Push-Location -LiteralPath $ScriptRootDir

$SaveFile = "demo_save_basic.txt"
$MissingFile = "demo_missing_file.txt"
Remove-Item -LiteralPath $SaveFile -ErrorAction SilentlyContinue
Remove-Item -LiteralPath $MissingFile -ErrorAction SilentlyContinue

Write-ModuleTitle -Title "环境检查"
Write-Host "[INFO] 使用可执行文件：$script:ResolvedExePath" -ForegroundColor Cyan

Write-ModuleTitle -Title "基础功能：账户管理"
Run-BankCase `
    -Name "开户、重复 ID、非法初始金额和查询" `
    -Commands @(
        "OPEN 1001 S save1001 1000",
        "OPEN 1002 C credit1002 500",
        "OPEN 1001 S dup1001 10",
        "OPEN 1003 S badneg -1",
        "OPEN 1004 C badcredit -100",
        "QUERY 1001",
        "QUERY 1002",
        "QUERY 1999",
        "QUERYALL"
    ) `
    -Expected "前两个开户输出 1；重复 ID、负数余额、负数信用额度输出 0；存在账户可查询，不存在账户输出 0；QUERYALL 输出当前用户全部账户。" `
    -ExpectedOutput @(
        "1",
        "1",
        "0",
        "0",
        "0",
        "1001 S save1001 1000.00",
        "1002 C credit1002 0.00 500.00",
        "0",
        "1001 S save1001 1000.00",
        "1002 C credit1002 0.00 500.00"
    ) | Out-Null

Run-BankCase `
    -Name "修改账户名、修改信用额度和销户边界" `
    -Commands @(
        "OPEN 1010 S oldname 100",
        "MODIFY NAME 1010 newname",
        "QUERY 1010",
        "MODIFY CREDIT 1010 200",
        "OPEN 1011 C creditmod 1000",
        "MODIFY CREDIT 1011 1500",
        "MODIFY CREDIT 1011 -1",
        "QUERY 1011",
        "CLOSE 1010",
        "WITHDRAW 1010 100",
        "CLOSE 1010",
        "QUERY 1010"
    ) `
    -Expected "修改名称成功；储蓄账户不能修改信用额度；信用额度可正常修改但不能为负；余额不为 0 销户失败，余额为 0 销户成功。" `
    -ExpectedOutput @(
        "1",
        "1",
        "1010 S newname 100.00",
        "0",
        "1",
        "1",
        "0",
        "1011 C creditmod 0.00 1500.00",
        "0",
        "1",
        "1",
        "0"
    ) | Out-Null

Write-ModuleTitle -Title "基础功能：资金交易"
Run-BankCase `
    -Name "存款和储蓄账户取款" `
    -Commands @(
        "OPEN 2001 S transS 1000",
        "DEPOSIT 2001 200",
        "DEPOSIT 2001 0",
        "DEPOSIT 2001 -10",
        "WITHDRAW 2001 300",
        "WITHDRAW 2001 2000",
        "QUERY 2001"
    ) `
    -Expected "正常存款成功；存款金额为 0 成功且余额不变；负数存款失败；储蓄账户余额内取款成功，余额不足取款失败。" `
    -ExpectedOutput @(
        "1",
        "1",
        "1",
        "0",
        "1",
        "0",
        "2001 S transS 900.00"
    ) | Out-Null

Run-BankCase `
    -Name "信用账户额度内透支和超额失败" `
    -Commands @(
        "OPEN 2002 C transC 500",
        "WITHDRAW 2002 300",
        "QUERY 2002",
        "WITHDRAW 2002 300",
        "QUERY 2002"
    ) `
    -Expected "信用账户额度内透支成功；超过信用额度失败，余额保持不变。" `
    -ExpectedOutput @(
        "1",
        "1",
        "2002 C transC -300.00 500.00",
        "0",
        "2002 C transC -300.00 500.00"
    ) | Out-Null

Run-BankCase `
    -Name "转账正常路径和异常边界" `
    -Commands @(
        "OPEN 2010 S src 1000",
        "OPEN 2011 S tgt 100",
        "TRANSFER 2010 2011 250",
        "QUERY 2010",
        "QUERY 2011",
        "TRANSFER 2010 2011 0",
        "TRANSFER 2010 2010 10",
        "TRANSFER 2999 2011 10",
        "TRANSFER 2010 2998 10",
        "TRANSFER 2010 2011 2000",
        "QUERY 2010",
        "QUERY 2011"
    ) `
    -Expected "正常转账成功；当前源码允许 0 金额转账；同账户、源账户不存在、目标账户不存在、余额不足均失败。" `
    -ExpectedOutput @(
        "1",
        "1",
        "1",
        "2010 S src 750.00",
        "2011 S tgt 350.00",
        "1",
        "0",
        "0",
        "0",
        "0",
        "2010 S src 750.00",
        "2011 S tgt 350.00"
    ) | Out-Null

Write-ModuleTitle -Title "基础功能：日期与利息"
Run-BankCase `
    -Name "日期显示、增加和设置边界" `
    -Commands @(
        "SHOW_DATE",
        "ADD_DAY 1",
        "SHOW_DATE",
        "ADD_DAY 0",
        "ADD_DAY -5",
        "SET_DATE 1970 1 10",
        "SHOW_DATE",
        "SET_DATE 1970 2 30",
        "SET_DATE 1970 1 5"
    ) `
    -Expected "初始日期为 1970-01-01；正常 ADD_DAY 和 SET_DATE 成功；ADD_DAY 为 0、负数、非法日期、过去日期均失败。" `
    -ExpectedOutput @(
        "Thursday, January 1, 1970",
        "1",
        "Friday, January 2, 1970",
        "0",
        "0",
        "1",
        "Saturday, January 10, 1970",
        "0",
        "0"
    ) | Out-Null

Run-BankCase `
    -Name "日期推进触发储蓄利息结算" `
    -Commands @(
        "OPEN 3001 S interest 1000",
        "ADD_DAY 31",
        "QUERY 3001"
    ) `
    -Expected "1 月整月结束后，储蓄账户按年利率 1.15% 结息，余额应变为 1000.98。" `
    -ExpectedOutput @(
        "1",
        "1",
        "3001 S interest 1000.98"
    ) | Out-Null

Write-ModuleTitle -Title "基础功能：日志与回滚"
Run-BankCase `
    -Name "空日志输出" `
    -Commands @(
        "LOG"
    ) `
    -Expected "没有任何成功状态变更命令时，LOG 输出 0。" `
    -ExpectedOutput @(
        "0"
    ) | Out-Null

Run-BankCase `
    -Name "成功操作写入日志且查询不写入日志" `
    -Commands @(
        "OPEN 4001 S logsave 100",
        "QUERY 4001",
        "DEPOSIT 4001 50",
        "LOG"
    ) `
    -Expected "OPEN 和 DEPOSIT 写入日志；QUERY 只输出账户信息，不应写入日志。" `
    -ExpectedOutput @(
        "1",
        "4001 S logsave 100.00",
        "1",
        "1 OPEN 4001 S logsave 100",
        "2 DEPOSIT 4001 50"
    ) | Out-Null

Run-BankCase `
    -Name "ROLLBACK 到指定日志 ID" `
    -Commands @(
        "LOGIN admin 123456",
        "OPEN 4010 S rollback 100",
        "DEPOSIT 4010 50",
        "WITHDRAW 4010 20",
        "ROLLBACK 2",
        "QUERY 4010",
        "LOG"
    ) `
    -Expected "管理员登录后回滚到日志 2，WITHDRAW 被撤销，账户余额恢复到 150.00，日志只保留前两条。" `
    -ExpectedOutput @(
        "1",
        "1",
        "1",
        "1",
        "1",
        "4010 S rollback 150.00",
        "1 OPEN 4010 S rollback 100",
        "2 DEPOSIT 4010 50"
    ) | Out-Null

Run-BankCase `
    -Name "ROLLBACK 0 清空状态和非法日志 ID 失败" `
    -Commands @(
        "LOGIN admin 123456",
        "OPEN 4020 S clear 100",
        "DEPOSIT 4020 20",
        "ROLLBACK 0",
        "QUERY 4020",
        "LOGIN admin 123456",
        "ROLLBACK 99"
    ) `
    -Expected "ROLLBACK 0 成功清空系统状态；清空后原账户查询失败；不存在的日志 ID 回滚失败。" `
    -ExpectedOutput @(
        "1",
        "1",
        "1",
        "1",
        "0",
        "1",
        "0"
    ) | Out-Null

Write-ModuleTitle -Title "基础功能：SAVE 与 RESUME"
Run-BankCase `
    -Name "SAVE 保存日志到文件且文件可读" `
    -Commands @(
        "LOGIN admin 123456",
        "OPEN 5001 S savefile 100",
        "DEPOSIT 5001 25",
        "SAVE $SaveFile"
    ) `
    -Expected "SAVE 输出 1；保存文件应存在，并包含 OPEN、DEPOSIT 和安全状态记录。" `
    -ExpectedOutput @(
        "1",
        "1",
        "1",
        "1"
    ) `
    -Check {
        param($output)
        if (-not (Test-Path -LiteralPath $SaveFile -PathType Leaf)) {
            return $false
        }
        $content = Get-Content -LiteralPath $SaveFile -Raw
        return (Assert-Contains -Output $content -Text "1 OPEN 5001 S savefile 100") -and
            (Assert-Contains -Output $content -Text "2 DEPOSIT 5001 25") -and
            (Assert-Contains -Output $content -Text "SECURITY_STATE admin 123456 0 0") -and
            (Assert-Contains -Output $content -Text "SECURITY_STATE default 123456 0 0")
    } `
    -FailureReason "SAVE 输出或保存文件内容不符合预期。请检查 SAVE 权限、FileManager 写入格式或工作目录。" | Out-Null

Run-BankCase `
    -Name "RESUME 从文件恢复初始系统" `
    -Commands @(
        "LOGIN admin 123456",
        "RESUME $SaveFile",
        "QUERY 5001",
        "LOG"
    ) `
    -Expected "初始状态下 RESUME 成功；账户 5001 恢复到 125.00；LOG 恢复 OPEN 和 DEPOSIT 两条业务日志。" `
    -ExpectedOutput @(
        "1",
        "1",
        "5001 S savefile 125.00",
        "1 OPEN 5001 S savefile 100",
        "2 DEPOSIT 5001 25"
    ) | Out-Null

Run-BankCase `
    -Name "非初始状态 RESUME 失败" `
    -Commands @(
        "LOGIN admin 123456",
        "OPEN 5010 S dirty 10",
        "RESUME $SaveFile",
        "QUERY 5010"
    ) `
    -Expected "当前日志非空时 RESUME 应输出 0，原有 dirty 账户保持存在。" `
    -ExpectedOutput @(
        "1",
        "1",
        "0",
        "5010 S dirty 10.00"
    ) | Out-Null

Run-BankCase `
    -Name "不存在文件 RESUME 失败" `
    -Commands @(
        "LOGIN admin 123456",
        "RESUME $MissingFile"
    ) `
    -Expected "文件不存在时 RESUME 输出 0。" `
    -ExpectedOutput @(
        "1",
        "0"
    ) | Out-Null

Write-ModuleTitle -Title "基础功能：多用户管理"
Run-BankCase `
    -Name "初始用户、管理员权限和用户名边界" `
    -Commands @(
        "WHOAMI",
        "QUERY_USERLIST",
        "CREATE_USER ufail",
        "SWITCH admin",
        "QUERY_USERLIST",
        "LOGIN admin 123456",
        "QUERY_USERLIST",
        "CREATE_USER u6001",
        "CREATE_USER u6001",
        "CREATE_USER bad-name",
        "QUERY_USERLIST",
        "WHOAMI",
        "SWITCH noone"
    ) `
    -Expected "初始当前用户为 default；普通用户不能管理用户；切换 admin 后仍需安全登录；创建普通用户成功，重复和非法用户名失败。" `
    -ExpectedOutput @(
        "default",
        "0",
        "0",
        "1",
        "0",
        "1",
        "USER admin 0",
        "USER default 0",
        "1",
        "0",
        "0",
        "USER admin 0",
        "USER default 0",
        "USER u6001 0",
        "admin",
        "0"
    ) | Out-Null

Run-BankCase `
    -Name "查询指定用户、删除用户和账户归属" `
    -Commands @(
        "LOGIN admin 123456",
        "SWITCH admin",
        "CREATE_USER u6002",
        "CREATE_USER empty6003",
        "SWITCH u6002",
        "OPEN 6101 S useracc 100",
        "QUERY 6101",
        "SWITCH admin",
        "QUERY_USER u6002",
        "DELETE_USER u6002",
        "DELETE_USER empty6003",
        "DELETE_USER admin",
        "SWITCH u6002",
        "QUERY 6101",
        "SWITCH default",
        "QUERY 6101",
        "WITHDRAW 6101 10"
    ) `
    -Expected "管理员可查询指定用户账户；有账户用户不能删除，无账户用户可删除，admin 不能删除；当前用户不能操作他人账户。" `
    -ExpectedOutput @(
        "1",
        "1",
        "1",
        "1",
        "1",
        "1",
        "6101 S useracc 100.00",
        "1",
        "6101 S useracc 100.00",
        "0",
        "1",
        "0",
        "1",
        "6101 S useracc 100.00",
        "1",
        "0",
        "0"
    ) | Out-Null

Run-BankCase `
    -Name "跨用户转账目标账户可属于其他用户" `
    -Commands @(
        "LOGIN admin 123456",
        "SWITCH admin",
        "CREATE_USER u6004",
        "SWITCH default",
        "OPEN 6201 S defsrc 500",
        "SWITCH u6004",
        "OPEN 6202 S usertgt 100",
        "SWITCH default",
        "TRANSFER 6201 6202 200",
        "QUERY 6201",
        "SWITCH u6004",
        "QUERY 6202"
    ) `
    -Expected "源账户必须属于当前用户；目标账户可属于其他用户，转账后双方余额正确变化。" `
    -ExpectedOutput @(
        "1",
        "1",
        "1",
        "1",
        "1",
        "1",
        "1",
        "1",
        "1",
        "6201 S defsrc 300.00",
        "1",
        "6202 S usertgt 300.00"
    ) | Out-Null

Write-ModuleTitle -Title "扩展功能：命令探测"
$SecuritySupported = Test-CommandSupported `
    -FeatureName "安全校验命令 LOGIN / WHOLOGIN" `
    -ProbeCommands @(
        "WHOLOGIN"
    ) `
    -Check {
        param($output)
        return Assert-OutputEquals -Output $output -ExpectedLines @("NONE")
    }

$FixedDepositSupported = Test-CommandSupported `
    -FeatureName "定期存款命令 FD_CREATE / FD_QUERY" `
    -ProbeCommands @(
        "OPEN 7900 S fdprobe 1000",
        "FD_CREATE 7900 100 30"
    ) `
    -Check {
        param($output)
        return Assert-OutputEquals -Output $output -ExpectedLines @("1", "1")
    }

$RealCreditSupported = Test-CommandSupported `
    -FeatureName "真实信用命令 CREDIT_CONSUME / CREDIT_BILL" `
    -ProbeCommands @(
        "OPEN 8900 C credprobe 1000",
        "CREDIT_CONSUME 8900 100"
    ) `
    -Check {
        param($output)
        return Assert-OutputEquals -Output $output -ExpectedLines @("1", "1")
    }

$InvestmentSupported = Test-CommandSupported `
    -FeatureName "投资理财命令 CREATE_PRODUCT / BUY_INVESTMENT" `
    -ProbeCommands @(
        "LOGIN admin 123456",
        "SWITCH admin",
        "CREATE_PRODUCT probeProd 0.01 1"
    ) `
    -Check {
        param($output)
        return Assert-OutputEquals -Output $output -ExpectedLines @("1", "1", "1")
    }

$SharedSupported = Test-CommandSupported `
    -FeatureName "共享账户命令 SHARE_ACCOUNT / QUERY_SHARED" `
    -ProbeCommands @(
        "LOGIN admin 123456",
        "SWITCH admin",
        "CREATE_USER shareprobe",
        "SWITCH default",
        "OPEN 9900 S shareprobeacc 100",
        "SHARE_ACCOUNT 9900 shareprobe"
    ) `
    -Check {
        param($output)
        return Assert-OutputEquals -Output $output -ExpectedLines @("1", "1", "1", "1", "1", "1")
    }

if ($SecuritySupported) {
    Write-ModuleTitle -Title "扩展功能：安全校验"
    Run-BankCase `
        -Name "登录失败锁定、管理员解锁和修改密码" `
        -Commands @(
            "WHOLOGIN",
            "LOGIN default wrong",
            "LOGIN default wrong",
            "LOGIN default wrong",
            "LOGIN default 123456",
            "LOGIN admin 123456",
            "UNLOCK_USER default",
            "LOGOUT",
            "WHOLOGIN",
            "LOGIN default 123456",
            "SET_PASSWORD 123456 newpass",
            "LOGOUT",
            "LOGIN default 123456",
            "LOGIN default newpass",
            "WHOLOGIN",
            "SET_PASSWORD newpass 123456"
        ) `
        -Expected "三次错误登录后 default 被锁定；admin 可解锁；用户登录后可修改密码；旧密码失效，新密码生效，最后改回默认密码。" `
        -ExpectedOutput @(
            "NONE",
            "0",
            "0",
            "0",
            "0",
            "1",
            "1",
            "1",
            "NONE",
            "1",
            "1",
            "1",
            "0",
            "1",
            "default",
            "1"
        ) | Out-Null
}
else {
    Write-Skip -Name "安全校验扩展测试" -Reason "未检测到 LOGIN / WHOLOGIN 等安全校验命令，跳过。"
}

if ($FixedDepositSupported) {
    Write-ModuleTitle -Title "扩展功能：储蓄账户定期存款"
    Run-BankCase `
        -Name "定期存款创建、查询和非法创建" `
        -Commands @(
            "OPEN 7001 S fdmain 1000",
            "OPEN 7002 C fdcredit 1000",
            "FD_CREATE 7001 600 30",
            "FD_QUERY 7001",
            "QUERY 7001",
            "FD_CREATE 7001 1000 30",
            "FD_CREATE 7002 100 30"
        ) `
        -Expected "储蓄账户可创建定期存款并从活期余额划转；余额不足创建失败；信用账户不能创建定期存款。" `
        -ExpectedOutput @(
            "1",
            "1",
            "1",
            "1 600.00 1970 1 1 1970 1 31 0.0180",
            "7001 S fdmain 400.00",
            "0",
            "0"
        ) | Out-Null

    Run-BankCase `
        -Name "定期存款提前部分支取、到期支取和重复支取失败" `
        -Commands @(
            "OPEN 7010 S fdwd 1000",
            "FD_CREATE 7010 600 30",
            "ADD_DAY 10",
            "FD_WITHDRAW 7010 1 200",
            "QUERY 7010",
            "FD_QUERY 7010",
            "ADD_DAY 20",
            "FD_WITHDRAW 7010 1 400",
            "QUERY 7010",
            "FD_QUERY 7010",
            "FD_WITHDRAW 7010 1 1"
        ) `
        -Expected "提前部分支取按活期利率计息；剩余本金仍可查询；到期支取按定期利率计息；全部支取后再次查询或支取失败。" `
        -ExpectedOutput @(
            "1",
            "1",
            "1",
            "1",
            "7010 S fdwd 600.06",
            "1 400.00 1970 1 1 1970 1 31 0.0180",
            "1",
            "1",
            "7010 S fdwd 1000.65",
            "0",
            "0"
        ) | Out-Null
}
else {
    Write-Skip -Name "定期存款扩展测试" -Reason "未检测到 FD_CREATE / FD_QUERY 等定期存款命令，跳过。"
}

if ($RealCreditSupported) {
    Write-ModuleTitle -Title "扩展功能：真实信用账户计息"
    Run-BankCase `
        -Name "信用消费、取现、账单、超额和非信用账户失败" `
        -Commands @(
            "OPEN 8001 C credext 1000",
            "OPEN 8002 S notcredit 500",
            "CREDIT_CONSUME 8001 300",
            "CREDIT_CASH 8001 200",
            "CREDIT_BILL 8001",
            "QUERY 8001",
            "CREDIT_CONSUME 8001 1000",
            "CREDIT_CONSUME 8002 10"
        ) `
        -Expected "信用消费和取现生成账单；余额减少为 -500.00；超过可用额度失败；储蓄账户调用信用扩展失败。" `
        -ExpectedOutput @(
            "1",
            "1",
            "1",
            "1",
            "1 C 300.00 300.00 1970 1 1 0",
            "2 W 200.00 200.00 1970 1 1 0",
            "8001 C credext -500.00 1000.00",
            "0",
            "0"
        ) | Out-Null

    Run-BankCase `
        -Name "信用取现次日起计息和还款" `
        -Commands @(
            "OPEN 8010 C creditdate 1000",
            "CREDIT_CONSUME 8010 100",
            "CREDIT_CASH 8010 100",
            "ADD_DAY 1",
            "QUERY 8010",
            "CREDIT_REPAY 8010 100",
            "CREDIT_BILL 8010",
            "ADD_DAY 35",
            "QUERY 8010",
            "CREDIT_REPAY 8010 200",
            "QUERY 8010",
            "CREDIT_BILL 8010",
            "SET_REPAY_DAY 8010 10",
            "SET_REPAY_DAY 8010 30"
        ) `
        -Expected "消费先还清；取现从次日起按日计息；还款后账单结清；还款日只能设置在 1-28。" `
        -ExpectedOutput @(
            "1",
            "1",
            "1",
            "1",
            "8010 C creditdate -200.00 1000.00",
            "1",
            "1 C 100.00 0.00 1970 1 1 1",
            "2 W 100.00 100.00 1970 1 1 0",
            "1",
            "8010 C creditdate -101.75 1000.00",
            "1",
            "8010 C creditdate 98.25 1000.00",
            "1 C 100.00 0.00 1970 1 1 1",
            "2 W 100.00 0.00 1970 1 1 1",
            "1",
            "0"
        ) | Out-Null

    Run-BankCase `
        -Name "信用消费免息期和逾期计息" `
        -Commands @(
            "OPEN 8011 C lateconsume 1000",
            "CREDIT_CONSUME 8011 100",
            "ADD_DAY 34",
            "QUERY 8011",
            "ADD_DAY 1",
            "QUERY 8011",
            "ADD_DAY 1",
            "QUERY 8011"
        ) `
        -Expected "消费在默认下月 5 日还款日前不计息；超过免息期后开始按日计息，余额从 -100.00 变为 -100.05。" `
        -ExpectedOutput @(
            "1",
            "1",
            "1",
            "8011 C lateconsume -100.00 1000.00",
            "1",
            "8011 C lateconsume -100.00 1000.00",
            "1",
            "8011 C lateconsume -100.05 1000.00"
        ) | Out-Null
}
else {
    Write-Skip -Name "真实信用账户扩展测试" -Reason "未检测到 CREDIT_CONSUME / CREDIT_BILL 等信用扩展命令，跳过。"
}

if ($InvestmentSupported) {
    Write-ModuleTitle -Title "扩展功能：投资理财"
    Run-BankCase `
        -Name "产品创建、购买、查询、余额不足和赎回" `
        -Commands @(
            "CREATE_PRODUCT prodfail 0.05 30",
            "LOGIN admin 123456",
            "SWITCH admin",
            "CREATE_PRODUCT prodA 0.05 30",
            "CREATE_PRODUCT prodA 0.05 30",
            "CREATE_PRODUCT prodBad -0.01 30",
            "SWITCH default",
            "OPEN 9001 S invsave 1000",
            "BUY_INVESTMENT 9001 prodA 400",
            "QUERY_INVESTMENT 9001",
            "QUERY 9001",
            "BUY_INVESTMENT 9001 prodA 1000",
            "ADD_DAY 30",
            "REDEEM_INVESTMENT 9001 prodA 400",
            "QUERY 9001",
            "QUERY_INVESTMENT 9001"
        ) `
        -Expected "非管理员创建产品失败；管理员可创建产品；重复和非法利率失败；用户可购买、查询、到期赎回；余额不足购买失败。" `
        -ExpectedOutput @(
            "0",
            "1",
            "1",
            "1",
            "0",
            "0",
            "1",
            "1",
            "1",
            "prodA 400.00 0.00 1970 1 31",
            "9001 S invsave 600.00",
            "0",
            "1",
            "1",
            "9001 S invsave 1001.64",
            "0"
        ) | Out-Null

    Run-BankCase `
        -Name "产品删除和重复删除" `
        -Commands @(
            "LOGIN admin 123456",
            "SWITCH admin",
            "CREATE_PRODUCT prodDel 0.03 10",
            "DELETE_PRODUCT prodDel",
            "DELETE_PRODUCT prodDel"
        ) `
        -Expected "管理员创建产品后可删除；已删除产品再次删除失败。" `
        -ExpectedOutput @(
            "1",
            "1",
            "1",
            "1",
            "0"
        ) | Out-Null
}
else {
    Write-Skip -Name "投资理财扩展测试" -Reason "未检测到 CREATE_PRODUCT / BUY_INVESTMENT 等投资理财命令，跳过。"
}

if ($SharedSupported) {
    Write-ModuleTitle -Title "扩展功能：共享账户"
    Run-BankCase `
        -Name "授权、查询、被授权操作、撤销和权限失效" `
        -Commands @(
            "LOGIN admin 123456",
            "SWITCH admin",
            "CREATE_USER shareuser",
            "SWITCH default",
            "OPEN 9101 S owneracc 500",
            "OPEN 9102 S ownertgt 100",
            "SHARE_ACCOUNT 9101 shareuser",
            "QUERY_SHARE_USERS 9101",
            "SWITCH shareuser",
            "QUERY_SHARED",
            "WITHDRAW 9101 100",
            "TRANSFER 9101 9102 50",
            "QUERY_SHARED",
            "SHARE_ACCOUNT 9102 default",
            "SWITCH default",
            "QUERY 9101",
            "QUERY 9102",
            "UNSHARE_ACCOUNT 9101 shareuser",
            "SWITCH shareuser",
            "WITHDRAW 9101 10",
            "QUERY_SHARED"
        ) `
        -Expected "账户所有者可授权；被授权用户可查询共享账户、取款、作为转账源账户；非所有者授权失败；撤销后共享权限失效。" `
        -ExpectedOutput @(
            "1",
            "1",
            "1",
            "1",
            "1",
            "1",
            "1",
            "SHARED_USER shareuser",
            "1",
            "9101 S owneracc 500.00",
            "1",
            "1",
            "9101 S owneracc 350.00",
            "0",
            "1",
            "9101 S owneracc 350.00",
            "9102 S ownertgt 150.00",
            "1",
            "1",
            "0",
            "0"
        ) | Out-Null
}
else {
    Write-Skip -Name "共享账户扩展测试" -Reason "未检测到 SHARE_ACCOUNT / QUERY_SHARED 等共享账户命令，跳过。"
}

Write-Host ""
Write-Host "============================================================" -ForegroundColor Cyan
Write-Host "[SUMMARY]" -ForegroundColor Cyan
Write-Host "Total: $script:Total"
Write-Host "Passed: $script:Passed" -ForegroundColor Green
Write-Host "Failed: $script:Failed" -ForegroundColor Red
Write-Host "Skipped: $script:Skipped" -ForegroundColor Yellow
Write-Host "============================================================" -ForegroundColor Cyan

Remove-Item -LiteralPath $SaveFile -ErrorAction SilentlyContinue

Pop-Location

if ($script:Failed -gt 0) {
    exit 1
}
else {
    exit 0
}
