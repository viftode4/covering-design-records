# Instant HTTP-Range fetcher for exact C(v,k,t) seeds from Zenodo 19735294 covers.json
# Uses Newton-style byte-offset interpolation over the sorted (t,k,v) index (~2-4 tiny Range requests per seed!).

param(
    [int]$MaxTargets = 30
)

[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$url = "https://zenodo.org/api/records/19735294/files/covers.json/content"
$ua = "Mozilla/5.0 (Windows NT 10.0; Win64; x64)"

$plan = Get-Content "fetch_plan.json" -Raw | ConvertFrom-Json
$totalBytes = [int64]$plan.total_bytes
$keyEst = @{}
foreach ($prop in $plan.key_est.PSObject.Properties) {
    $keyEst[$prop.Name] = $prop.Value
}

New-Item -ItemType Directory -Force -Path "seeds" | Out-Null

function Fetch-Range([int64]$start, [int64]$len) {
    if ($start -lt 0) { $start = 0 }
    $end = $start + $len - 1
    if ($end -ge $totalBytes) { $end = $totalBytes - 1 }
    for ($retry = 0; $retry -lt 3; $retry++) {
        try {
            $req = [Net.HttpWebRequest]::Create($url)
            $req.UserAgent = $ua
            $req.Timeout = 25000
            $req.ReadWriteTimeout = 25000
            $req.AddRange($start, $end)
            $resp = $req.GetResponse()
            $sr = New-Object IO.StreamReader($resp.GetResponseStream(), [Text.Encoding]::ASCII)
            $txt = $sr.ReadToEnd()
            $sr.Close()
            $resp.Close()
            return $txt
        } catch {
            Start-Sleep -Milliseconds (500 * ($retry + 1))
        }
    }
    return $null
}

$fetched = 0
$failed = 0
$targets = $plan.targets | Select-Object -First $MaxTargets

foreach ($t in $targets) {
    $key = $t.key
    $outFile = "seeds\C_$($t.v)_$($t.k)_$($t.t).txt"
    if (Test-Path $outFile) {
        Write-Host "[SKIP] $key already exists ($outFile)"
        $fetched++
        continue
    }

    $targetIdx = [int]$t.idx
    $estOff = [int64]$t.est_off
    $estLen = [int64]$t.est_len
    $needle = '"' + $key + '": ['

    $lo = [Math]::Max([int64]0, $estOff - 250000000)
    $hi = [Math]::Min($totalBytes - 1, $estOff + 250000000)
    $probe = $estOff
    $foundAbs = [int64]-1
    $emptyHits = 0

    for ($iter = 0; $iter -lt 20; $iter++) {
        $winLen = [Math]::Max([int64]262144, [int64]($estLen * 2 + 131072))
        $winStart = [Math]::Max([int64]0, $probe - 65536)
        $chunk = Fetch-Range $winStart $winLen
        if ($null -eq $chunk) { break }

        $posInChunk = $chunk.IndexOf($needle, [StringComparison]::Ordinal)
        if ($posInChunk -ge 0) {
            $foundAbs = $winStart + $posInChunk
            break
        }

        # Find any C(v,k,t) keys in chunk to calibrate jump
        $matches = [regex]::Matches($chunk, '"C\(\d+,\d+,\d+\)"')
        if ($matches.Count -eq 0) {
            # Landed inside a giant entry (some t>=5 entries are 5-30 MB): stride out cleanly
            $emptyHits++
            $stride = [int64](4194304 * $emptyHits)
            if (($emptyHits % 2) -eq 1) { $probe = [Math]::Min($hi, $probe + $stride) }
            else { $probe = [Math]::Max($lo, $probe - $stride) }
            continue
        }
        $emptyHits = 0

        $firstKey = $matches[0].Value.Trim('"')
        $lastKey = $matches[$matches.Count - 1].Value.Trim('"')
        $firstInfo = $keyEst[$firstKey]
        $lastInfo = $keyEst[$lastKey]
        if ($null -eq $firstInfo -or $null -eq $lastInfo) {
            $probe = [int64](($lo + $hi) / 2)
            continue
        }
        $fIdx = [int]$firstInfo[0]
        $lIdx = [int]$lastInfo[0]

        if ($targetIdx -lt $fIdx) {
            $hi = [Math]::Min($hi, $winStart)
            $delta = [int64]$estOff - [int64]$firstInfo[1]
            $nextP = ($winStart + $matches[0].Index) + $delta
            if ($nextP -lt $lo -or $nextP -ge $hi) { $nextP = [int64](($lo + $hi) / 2) }
            $probe = $nextP
        } elseif ($targetIdx -gt $lIdx) {
            $lo = [Math]::Max($lo, $winStart + $matches[$matches.Count - 1].Index)
            $delta = [int64]$estOff - [int64]$lastInfo[1]
            $nextP = ($winStart + $matches[$matches.Count - 1].Index) + $delta
            if ($nextP -le $lo -or $nextP -gt $hi) { $nextP = [int64](($lo + $hi) / 2) }
            $probe = $nextP
        } else {
            # Target index lies between firstKey and lastKey in this chunk, meaning key wasn't present? Break.
            break
        }
    }

    if ($foundAbs -lt 0) {
        Write-Host "[MISS] $key (b=$($t.b_live)) could not locate in 14 probes"
        $failed++
        continue
    }

    # Fetch exact entry bytes starting at foundAbs
    $fetchLen = [int64]([Math]::Ceiling($estLen * 1.35) + 8192)
    $body = Fetch-Range $foundAbs $fetchLen
    if ($null -eq $body) {
        Write-Host "[ERR]  $key download failed"
        $failed++
        continue
    }
    $startBr = $body.IndexOf('[')
    $endMarker = $body.IndexOf("`n]", $startBr)
    if ($endMarker -lt 0) { $endMarker = $body.IndexOf("`r`n]", $startBr) }
    if ($endMarker -lt 0) {
        # Fetch a bit more
        $body = Fetch-Range $foundAbs ($fetchLen * 2)
        $startBr = $body.IndexOf('[')
        $endMarker = $body.IndexOf("`n]", $startBr)
        if ($endMarker -lt 0) { $endMarker = $body.IndexOf("`r`n]", $startBr) }
    }
    if ($startBr -lt 0 -or $endMarker -lt 0) {
        Write-Host "[PARSE-ERR] $key missing closing bracket"
        $failed++
        continue
    }

    $inner = $body.Substring($startBr + 1, $endMarker - $startBr - 1)
    $blkMatches = [regex]::Matches($inner, '\[([0-9,\s]+)\]')
    if ($blkMatches.Count -ne [int]$t.b_live) {
        Write-Host "[COUNT-MISMATCH] $key got $($blkMatches.Count) blocks, expected $($t.b_live)"
        $failed++
        continue
    }

    $sb = New-Object System.Text.StringBuilder
    foreach ($bm in $blkMatches) {
        $nums = $bm.Groups[1].Value.Split(',') | ForEach-Object { [int]$_.Trim() } | Sort-Object
        [void]$sb.AppendLine(($nums -join ' '))
    }
    [IO.File]::WriteAllText((Join-Path (Get-Location) $outFile), $sb.ToString(), [Text.Encoding]::ASCII)
    Write-Host "[OK]   $key -> $outFile (b=$($blkMatches.Count), off=$foundAbs, $($t.ratio)x LB, $($t.date))"
    $fetched++
}

Write-Host "`nFetch summary: fetched=$fetched, failed=$failed"
