# Polite bulk chunk extractor from Zenodo 19735294 covers.json (only 1 HTTP request per 1.5 MB slice -> zero rate-limit!)
# Automatically extracts every complete C(v,k,t) inside each slice that matches live CSVs (b_seed == b_live) and is not in exclude_wynand.txt.

[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$url = "https://zenodo.org/api/records/19735294/files/covers.json/content"
$ua = "Mozilla/5.0 (Windows NT 10.0; Win64; x64)"

# Load live VKT map & Wynand exclusion via python helper into JSON
python -c "
import json, os
live = {}
for p in ['CoveringRepositoryArchiveVKT.txt', 'systems_T4_M4.csv', 'systems_T5_M5.csv', 'export.csv']:
    if not os.path.isfile(p): continue
    for line in open(p, encoding='utf-8-sig'):
        s = line.strip()
        if not s: continue
        pts = [x.strip() for x in s.split(',')] if ',' in s else s.split()
        if len(pts) < 5: continue
        try: v,k,t,m,b = (int(pts[i]) for i in range(5))
        except: continue
        if m == t:
            k3 = f'C({v},{k},{t})'
            if k3 not in live or b < live[k3]: live[k3] = b
excl = set()
if os.path.isfile('exclude_wynand.txt'):
    for line in open('exclude_wynand.txt'):
        pts = [x.strip() for x in line.strip().split(',')]
        if len(pts) >= 3 and pts[0].isdigit(): excl.add(f'C({int(pts[0])},{int(pts[1])},{int(pts[2])})')
json.dump({'live': live, 'excl': sorted(excl)}, open('_live_filter.json', 'w'))
"

$filt = Get-Content "_live_filter.json" -Raw | ConvertFrom-Json
$liveMap = @{}
foreach ($p in $filt.live.PSObject.Properties) { $liveMap[$p.Name] = [int]$p.Value }
$exclSet = New-Object 'System.Collections.Generic.HashSet[string]'
foreach ($e in $filt.excl) { [void]$exclSet.Add($e) }

New-Item -ItemType Directory -Force -Path "seeds" | Out-Null

# Compute exact anchors from fetch_plan.json + verified offsets (+6.46MB shift around t=4,k=10..14)
$slices = @(
    @{ name="t4_k14"; start=[int64]331950000; len=[int64]1500000 },
    @{ name="t4_k13"; start=[int64]323450000; len=[int64]1200000 },
    @{ name="t4_k12"; start=[int64]311500000; len=[int64]1500000 },
    @{ name="t4_k11"; start=[int64]294000000; len=[int64]1500000 }
)

$saved = 0
foreach ($sl in $slices) {
    Write-Host "Fetching slice $($sl.name) ($($sl.start) + $($sl.len))..."
    $txt = $null
    for ($r = 0; $r -lt 4; $r++) {
        try {
            $req = [Net.HttpWebRequest]::Create($url)
            $req.UserAgent = $ua
            $req.Timeout = 45000
            $req.ReadWriteTimeout = 45000
            $req.AddRange($sl.start, $sl.start + $sl.len - 1)
            $resp = $req.GetResponse()
            $sr = New-Object IO.StreamReader($resp.GetResponseStream(), [Text.Encoding]::ASCII)
            $txt = $sr.ReadToEnd()
            $sr.Close()
            $resp.Close()
            break
        } catch {
            Write-Host "  retry $($r+1): $($_.Exception.Message)"
            Start-Sleep -Seconds (4 * ($r + 1))
        }
    }
    if ($null -eq $txt) { continue }

    $entryMatches = [regex]::Matches($txt, '"(C\((\d+),(\d+),(\d+)\))": \[([\s\S]*?)\r?\n\]')
    Write-Host "  found $($entryMatches.Count) complete entries in slice $($sl.name)"
    foreach ($em in $entryMatches) {
        $key = $em.Groups[1].Value
        $v = [int]$em.Groups[2].Value
        $k = [int]$em.Groups[3].Value
        $t = [int]$em.Groups[4].Value
        if ($v -gt 64 -or $t -lt 4 -or $exclSet.Contains($key)) { continue }
        if (-not $liveMap.ContainsKey($key)) { continue }
        $bLive = $liveMap[$key]
        if ($bLive -lt 80 -or $bLive -gt 1200) { continue }

        $outFile = "seeds\C_${v}_${k}_${t}.txt"
        if (Test-Path $outFile) { continue }

        $blkMatches = [regex]::Matches($em.Groups[5].Value, '\[([0-9,\s]+)\]')
        if ($blkMatches.Count -ne $bLive) { continue }

        $sb = New-Object System.Text.StringBuilder
        foreach ($bm in $blkMatches) {
            $nums = $bm.Groups[1].Value.Split(',') | ForEach-Object { [int]$_.Trim() } | Sort-Object
            [void]$sb.AppendLine(($nums -join ' '))
        }
        [IO.File]::WriteAllText((Join-Path (Get-Location) $outFile), $sb.ToString(), [Text.Encoding]::ASCII)
        Write-Host "  [SAVED] $key -> $outFile (b=$bLive)"
        $saved++
    }
    Start-Sleep -Seconds 3
}

Remove-Item "_live_filter.json" -ErrorAction SilentlyContinue
Write-Host "Bulk chunk fetch complete! New verified-count seeds saved: $saved"
