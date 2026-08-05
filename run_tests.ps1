$update = $args -contains "--update"
$pass = 0
$fail = 0

# Error cases
foreach ($f in Get-ChildItem -Path tests/errors/*.bnl) {
    $exp = $f.FullName.Replace('.bnl', '.expected.txt')
    $out = $f.FullName.Replace('.bnl', '.actual.txt')
    
    $output = & ./build/bnlangc.exe $f.FullName 2>&1
    $output -join "`n" | Out-File -FilePath $out -Encoding utf8
    
    if ($update) {
        Copy-Item -Path $out -Destination $exp -Force
    }
    
    $exp_content = (Get-Content $exp -Raw) -replace "\ufeff", "" -replace "`r", ""
    $out_content = (Get-Content $out -Raw) -replace "\ufeff", "" -replace "`r", ""
    
    if ($out_content.Trim() -eq $exp_content.Trim()) {
        $pass++
    } else {
        Write-Host "FAIL: $f"
        $fail++
    }
    Remove-Item -Path $out -ErrorAction SilentlyContinue
}

# Positive cases
foreach ($f in Get-ChildItem -Path tests/cases/*.bnl) {
    $exp = $f.FullName.Replace('.bnl', '.expected.c')
    $out = $f.FullName.Replace('.bnl', '.actual.c')
    
    $output = & ./build/bnlangc.exe $f.FullName 2>&1
    $output -join "`n" | Out-File -FilePath $out -Encoding utf8
    
    if ($update) {
        Copy-Item -Path $out -Destination $exp -Force
    }
    
    $exp_content = (Get-Content $exp -Raw) -replace "\ufeff", "" -replace "`r", ""
    $out_content = (Get-Content $out -Raw) -replace "\ufeff", "" -replace "`r", ""
    
    if ($out_content.Trim() -eq $exp_content.Trim()) {
        $pass++
    } else {
        Write-Host "FAIL: $f"
        $fail++
    }
    Remove-Item -Path $out -ErrorAction SilentlyContinue
}

Write-Host "passed $pass, failed $fail"
if ($fail -gt 0) { exit 1 }
exit 0
