# Lab 3 – Game Development

This C++20 project models a game development studio. It covers team planning, level and quest design, asset management, build scheduling, quality checks, and staged releases.

## Build and run

Run these commands from the directory containing the `lab3` folder.

```sh
make -C lab3
./lab3/build/lab3
make -C lab3 test
make -C lab3 coverage CXX=g++ GCOV=gcov
```

The project uses GNU Make and a C++20 compiler. The coverage check requires Python 3.9 or later and matching versions of GCC and gcov.

`make test` runs the domain tests and a separate build-retry test executable. The suite reported 448 checks plus the retry scenarios. `make coverage` measures executable lines in the domain model, including instrumented header lines, and requires coverage strictly above 90%. The verified run measured **93.58%** (2,974 of 3,178 executable lines). The generated report is available at `lab3/build/coverage/unit-coverage.txt`.

## Console menu

Enter a menu number, then supply each requested value on its own line. Use `0` to go back or exit from the main menu. Names can contain spaces. A new session starts with the Lighthouse project, two team members, three zones (`beach`, `workshop`, and `tower`), and two assets (`lamp` and `waves`). The application keeps changes in memory until exit.

| Area | Available actions |
|---|---|
| 1. Team tasks | Add and list tasks, set prerequisites, assign and start work, and confirm review before completion |
| 2. Level and routes | List zones and links, add zones and connections, toggle traversal conditions, and find the shortest route |
| 3. Assets and scene | List assets and placed objects, import a PNG or OGG file, place an object, and check the scene's asset budget |
| 4. Builds | Queue a source revision, run the next build, and inspect the queue and completed builds |
| 5. Testing and releases | Record FPS, load time, memory, and draw calls, check release gates, start a rollout, record observations, and roll back to a stable version |

### Demonstration session

Start a fresh session. Enter the following values in order. The empty line after `demo-1` selects the sample source revision.

```text
1
1
map
Draw the level map
2
1
3
4
map
5
map
reviewer
2
0
2
5
beach
tower
4
bridge_open
5
beach
tower
0
4
1
demo-1

1
2
0
5
1
lighthouse-build-1
65
90
1000
12
2
lighthouse-build-1
1.0.0
10
3
200
1
0
0
```

The session completes task `map`, reduces the route from the beach to the tower from 6 minutes to 3 by opening the bridge, and creates build `lighthouse-build-1`. The entered measurements pass all four checks. One error in 200 observations advances the rollout from 10% to 25%.

`app/main.cpp` starts the console, and `app/Console.cpp` handles menu input and calls the domain model in `src/`. The console's build and release actions model a game project's pipeline. GitHub Actions builds and publishes the actual Lab 3 executable.

## GitHub Actions and releases

The shared workflow builds Lab 3 on Linux, runs the tests and coverage check, and analyzes the source with cppcheck. A `lab3-v*` tag enables publication of the verified Linux archive after all CI jobs pass.

Download `lab3-linux-x86_64.tar.gz` for Linux x86-64, or run it under Ubuntu in WSL on Windows x64. Run these commands from the directory containing the archive.

```sh
tar -xzf lab3-linux-x86_64.tar.gz
./lab3
```

[Lab 3 v1.0.0 on GitHub Releases](https://github.com/vurtigou/ppois_labs/releases/tag/lab3-v1.0.0)

## Assignment inventory

| Item | Implemented |
|---|---:|
| Domain classes | 50 |
| Declared instance fields | 295 |
| Domain behaviors | 144 listed below |
| Field associations | 71 directed class pairs |
| Custom exceptions | 18 including the base exception |

The inventory covers the 50 domain classes in `include/`. Fields count once in the declaring class. An association is a unique directed pair of domain classes linked by a field, including class types held in containers or through pointers. Nested helper types and console classes are outside these totals. The arrow in the class tables indicates inheritance within the domain model.

## Classes, fields, methods, and associations

### Studio, team, and planning

| Class | Fields | Declared methods | Field associations |
|---|---|---|---|
| `GameStudio` | 4. `id_`, `name_`, `members_`, `projects_` | `GameStudio` (2 overloads), `operator=`, `id`, `name`, `registerMember`, `openProject`, `allocateMember`, `weeklyCapacityReport`, `rebalanceAllocations`, `registeredMember`, `allocatedHours`, `validateRebalance` | `GameProject`, `TeamMember` |
| `GameProject` | 11. `id_`, `name_`, `team_`, `backlog_`, `design_`, `assetCatalog_`, `pipeline_`, `bugTracker_`, `sprints_`, `milestones_`, `releaseChannels_` | `GameProject` (2 overloads), `~GameProject`, `operator=`, `id`, `name`, `team`, `backlog`, `design`, `assetCatalog`, `pipeline`, `bugTracker`, `startSprint`, `planMilestone`, `checkReleaseReadiness`, `findMilestone`, `validateSprint`, `validateMilestone` | `AssetCatalog`, `Backlog`, `BugTracker`, `BuildPipeline`, `DevelopmentTeam`, `GameDesign`, `Milestone`, `ReleaseChannel`, `Sprint` |
| `DevelopmentTeam` | 4. `id_`, `name_`, `allocations_`, `minimumReviewers_` | `DevelopmentTeam` (2 overloads), `operator=`, `assignTask`, `chooseReviewers`, `weeklyCapacity` | `TeamMember` |
| `TeamMember` | 5. `id_`, `name_`, `skills_`, `weeklyCapacityHours_`, `committedTasks_` | `TeamMember` (2 overloads), `operator=`, `id`, `name`, `weeklyCapacityHours`, `hasSkill`, `freeHours`, `bookTask`, `peakCommittedHours`, `releaseTask` | `DevTask` |
| `Backlog` | 4. `projectId_`, `tasks_`, `reservedTaskIds_`, `priorityWeights_` | `Backlog`, `registerTask`, `findTask`, `rankReadyTasks`, `reserveTasks`, `releaseTasks`, `isRegistered`, `isReady`, `weightFor`, `collectForReservation`, `validatePrerequisites` | `DevTask` |
| `DevTask` | 15. `id_`, `projectId_`, `title_`, `priority_`, `requiredSkill_`, `estimatedHours_`, `dueDate_`, `plannedWeek_`, `status_`, `startedOn_`, `completedOn_`, `assignee_`, `reviewerIds_`, `dependencies_`, `workLogs_` | `DevTask` (2 overloads), `operator=`, `id`, `projectId`, `priority`, `requiredSkill`, `estimatedHours`, `dueDate`, `plannedWeek`, `status`, `completedOn`, `assignee`, `reviewerIds`, `dependencies`, `workLogs`, `addPrerequisite`, `startWork`, `completeTask`, `checkStartConditions`, `hasActivityAfter`, `assignTo`, `setReviewerIds`, `returnToBacklog` | `TaskDependency`, `TeamMember`, `WorkLog` |
| `TaskDependency` | 3. `predecessor_`, `successor_`, `lagDays_` | `TaskDependency`, `predecessor`, `successor`, `lagDays`, `earliestStart`, `blocksStart` | `DevTask` |
| `WorkLog` | 5. `id_`, `member_`, `task_`, `startedAt_`, `finishedAt_` | `WorkLog`, `postWork`, `splitHoursByDay`, `validateInterval`, `lastWorkedDay`, `overlaps`, `validateMemberHistory` | `DevTask`, `TeamMember` |
| `Sprint` | 6. `id_`, `startsAt_`, `endsAt_`, `capacityHours_`, `tasks_`, `completedAt_` | `Sprint` (2 overloads), `operator=`, `id`, `tasks`, `completedAt`, `forecastHours`, `closeSprint` | `DevTask` |
| `Milestone` | 6. `id_`, `name_`, `deadline_`, `requiredTasks_`, `baselineStart_`, `workHoursPerDay_` | `Milestone`, `id`, `requiredTasks`, `workHoursPerDay`, `forecastFinish`, `deadlineSlackDays` | `DevTask` |

### Game and level design

| Class | Fields | Declared methods | Field associations |
|---|---|---|---|
| `GameDesign` | 7. `projectId_`, `version_`, `levels_`, `quests_`, `startingLevelId_`, `levelOrder_`, `designFlags_` | `GameDesign` (2 overloads), `operator=`, `projectId`, `version`, `levels`, `quests`, `startingLevelId`, `levelOrder`, `designFlags`, `registerLevel`, `registerQuest`, `setStartingLevel`, `setLevelOrder`, `setDesignFlags`, `advanceVersion`, `validatePlayableDesign`, `estimateCampaignMinutes`, `validateLevelOrder`, `validateQuestZones` | `GameLevel`, `Quest` |
| `GameLevel` | 8. `id_`, `name_`, `scene_`, `zones_`, `connections_`, `entryZoneId_`, `exitZoneId_`, `mandatory_` | `GameLevel` (2 overloads), `operator=`, `id`, `name`, `scene` (2 overloads), `entryZoneId`, `exitZoneId`, `mandatory`, `zones`, `connections`, `registerZone`, `connectZones`, `shortestRoute`, `findUnreachableZones`, `findCriticalConnections`, `requireZone`, `accessibleConnections`, `reachableZones` | `LevelZone`, `Scene`, `ZoneConnection` |
| `LevelZone` | 6. `id_`, `name_`, `widthMeters_`, `heightMeters_`, `spawnPoints_`, `encounters_` | `LevelZone` (2 overloads), `operator=`, `id`, `name`, `widthMeters`, `heightMeters`, `spawnPoints`, `encounters`, `registerEncounter`, `placeSpawnPoint`, `validateSpawnCapacity` | `Encounter`, `SpawnPoint` |
| `ZoneConnection` | 4. `source_`, `destination_`, `travelMinutes_`, `requiredFlag_` | `ZoneConnection`, `source`, `destination`, `travelMinutes`, `requiredFlag`, `allowsTraversal`, `arrivalMinute` | `LevelZone` |
| `EnemyArchetype` | 6. `id_`, `name_`, `kind_`, `health_`, `contactDamage_`, `scalingFactor_` | `EnemyArchetype`, `id`, `name`, `kind`, `health`, `contactDamage`, `scalingFactor`, `statsAtDifficulty`, `estimateDefeatSeconds` | — |
| `SpawnPoint` | 8. `id_`, `xMeters_`, `yMeters_`, `enemyKind_`, `maxAlive_`, `cooldownSeconds_`, `occupiedUntil_`, `lastReservationSecond_` | `SpawnPoint`, `id`, `xMeters`, `yMeters`, `enemyKind`, `maxAlive`, `cooldownSeconds`, `reserveSpawns`, `nextAvailableSecond`, `availableSlots`, `resetReservations`, `reserveSlots` | — |
| `Encounter` | 6. `id_`, `enemyCounts_`, `timeLimitSeconds_`, `threatBudget_`, `mandatory_`, `singleWave_` | `Encounter`, `id`, `enemyCounts`, `timeLimitSeconds`, `threatBudget`, `mandatory`, `singleWave`, `planWaves`, `verifyThreatBudget`, `estimateDuration`, `prepareGroups`, `scheduleWaves`, `scheduleGroup`, `nextWaveSecond` | `EnemyArchetype` |
| `Quest` | 6. `id_`, `title_`, `objectives_`, `reward_`, `rewardClaimed_`, `requiredForCampaign_` | `Quest`, `id`, `title`, `objectives`, `reward`, `rewardClaimed`, `requiredForCampaign`, `registerObjective`, `orderObjectives`, `applyProgress`, `claimRewards`, `completedObjectives`, `completed` | `QuestObjective`, `RewardTable` |
| `QuestObjective` | 6. `id_`, `eventType_`, `zone_`, `requiredCount_`, `progressCount_`, `prerequisiteIds_` | `QuestObjective`, `id`, `eventType`, `zone`, `requiredCount`, `progressCount`, `prerequisiteIds`, `acceptEvent`, `remainingEvents` | `LevelZone` |
| `RewardTable` | 4. `id_`, `weights_`, `quantities_`, `guaranteedRewardIds_` | `RewardTable`, `id`, `weights`, `quantities`, `guaranteedRewardIds`, `rollRewards`, `expectedQuantity`, `totalWeight`, `validate` | — |

### Assets and scenes

| Class | Fields | Declared methods | Field associations |
|---|---|---|---|
| `GameAsset` | 5. `id_`, `name_`, `format_`, `revisions_`, `approvedVersion_` | `GameAsset` (2 overloads), `~GameAsset`, `operator=`, `id`, `name`, `format`, `revisions`, `approvedVersion`, `approvedRevision`, `registerRevision`, `approveRevision`, `compareRevisions`, `findRevision`, `validateNewRevision` | `AssetRevision` |
| `TextureAsset` ← `GameAsset` | 4. `widthPixels_`, `heightPixels_`, `bytesPerPixel_`, `mipLevels_` | `TextureAsset`, `widthPixels`, `heightPixels`, `bytesPerPixel`, `mipLevels`, `estimateTextureMemory`, `fitTextureDimensions` | — |
| `AudioAsset` ← `GameAsset` | 4. `durationSeconds_`, `sampleRateHz_`, `channels_`, `bitsPerSample_` | `AudioAsset`, `durationSeconds`, `sampleRateHz`, `channels`, `bitsPerSample`, `estimatePcmBytes`, `fitAudioBitrate` | — |
| `AssetRevision` | 6. `assetId_`, `version_`, `contentHash_`, `byteSize_`, `createdAt_`, `content_` | `AssetRevision` (2 overloads), `assetId`, `version`, `contentHash`, `byteSize`, `createdAt`, `content`, `hashContent`, `verifyContent`, `repack`, `validateIdentity` | — |
| `AssetDependency` | 3. `owner_`, `required_`, `minimumVersion_` | `AssetDependency`, `owner`, `required`, `minimumVersion`, `acceptsRevision`, `mergeVersionRequirements` | `GameAsset` |
| `AssetBudget` | 4. `maxTotalBytes_`, `maxTextureMemoryBytes_`, `maxAudioBytes_`, `formatByteCaps_` | `AssetBudget`, `maxTotalBytes`, `maxTextureMemoryBytes`, `maxAudioBytes`, `formatByteCaps`, `checkCatalogBudget`, `recommendSpaceSavings` | — |
| `AssetCatalog` | 5. `projectId_`, `assets_`, `dependencies_`, `allowedFormats_`, `budget_` | `AssetCatalog` (2 overloads), `operator=`, `projectId`, `assets`, `dependencies`, `allowedFormats`, `budget`, `findAsset`, `approvedRevisions`, `registerAsset`, `linkAssets`, `resolveAssetVersions`, `planAssetRemoval`, `requireRegistered`, `validateApproval`, `outgoingDependencies`, `reachesAsset`, `collectDependents` | `AssetBudget`, `AssetDependency`, `GameAsset` |
| `Prefab` | 5. `id_`, `name_`, `defaultWidthMeters_`, `defaultHeightMeters_`, `assets_` | `Prefab` (2 overloads), `operator=`, `id`, `name`, `defaultWidthMeters`, `defaultHeightMeters`, `assets`, `instantiate`, `estimatePrefabBytes` | `GameAsset` |
| `Scene` | 6. `id_`, `name_`, `objects_`, `objectLimit_`, `widthMeters_`, `heightMeters_` | `Scene` (2 overloads), `operator=`, `id`, `name`, `objects`, `objectLimit`, `widthMeters`, `heightMeters`, `placeObject`, `collectSceneAssetIds`, `validatePlacement` | `SceneObject` |
| `SceneObject` | 7. `id_`, `xMeters_`, `yMeters_`, `widthMeters_`, `heightMeters_`, `prefab_`, `ownAssets_` | `SceneObject` (2 overloads), `operator=`, `id`, `xMeters`, `yMeters`, `widthMeters`, `heightMeters`, `prefab`, `ownAssets`, `collidesWith`, `moveWithinScene`, `overlapsAt` | `GameAsset`, `Prefab` |

### Builds and platforms

| Class | Fields | Declared methods | Field associations |
|---|---|---|---|
| `PlatformTarget` | 6. `id_`, `architecture_`, `supportedFeatures_`, `allowedCompression_`, `supportedOptimizations_`, `installationLimitBytes_` | `PlatformTarget`, `id`, `architecture`, `supportedFeatures`, `allowedCompression`, `supportedOptimizations`, `installationLimitBytes`, `operator==`, `checkInstallability`, `suggestFeatures` | — |
| `BuildProfile` | 5. `id_`, `target_`, `optimization_`, `featureFlags_`, `compression_` | `BuildProfile`, `id`, `target`, `optimization`, `featureFlags`, `compression`, `validateForTarget`, `makeProfileFingerprint`, `serializeParameters` | `PlatformTarget` |
| `SourceRevision` | 4. `commitId_`, `contentHash_`, `files_`, `committedAt_` | `SourceRevision` (2 overloads), `commitId`, `contentHash`, `files`, `committedAt`, `diffSourceFiles`, `verifySourceHash`, `normalizeFiles`, `calculateHash` | — |
| `BuildManifest` | 8. `projectId_`, `source_`, `profile_`, `designVersion_`, `designHash_`, `designSnapshot_`, `assetVersions_`, `metrics_` | `BuildManifest`, `projectId`, `source`, `profile`, `designVersion`, `designHash`, `designSnapshot`, `assetVersions`, `metrics`, `capture`, `calculateBuildKey`, `diffManifest`, `makePackage`, `verifySnapshot`, `serializeMetadata` | `AssetRevision`, `BuildProfile`, `SourceRevision` |
| `BuildArtifact` | 5. `name_`, `blob_`, `checksum_`, `manifestKey_`, `byteSize_` | `BuildArtifact` (2 overloads), `name`, `blob`, `checksum`, `manifestKey`, `byteSize`, `verifyArtifact`, `splitArtifact`, `verifyBundle`, `bundleSize` | — |
| `BuildCache` | 3. `maxBytes_`, `artifactsByKey_`, `lastUsedAtByKey_` | `BuildCache`, `maxBytes`, `entryCount`, `reuseArtifacts`, `cacheArtifacts`, `usedBytes`, `evictUntilFits` | `BuildArtifact` |
| `BuildJob` | 9. `id_`, `manifest_`, `status_`, `queuedAt_`, `priority_`, `attemptCount_`, `maxAttempts_`, `nextAttemptAt_`, `failureReason_` | `BuildJob`, `id`, `manifest`, `status`, `queuedAt`, `priority`, `attemptCount`, `maxAttempts`, `nextAttemptAt`, `failureReason`, `isReady`, `beginBuild`, `finishBuildAttempt`, `scheduleRetry`, `cancel` | `BuildManifest` |
| `GameBuild` | 6. `id_`, `projectId_`, `buildNumber_`, `manifest_`, `artifacts_`, `builtAt_` | `GameBuild`, `id`, `projectId`, `buildNumber`, `manifest`, `artifacts`, `builtAt`, `verifyBuildIntegrity`, `compareBuildSize` | `BuildArtifact`, `BuildManifest` |
| `BuildPipeline` | 5. `projectId_`, `pendingJobs_`, `failedJobs_`, `builds_`, `cache_` | `BuildPipeline` (2 overloads), `operator=`, `projectId`, `pendingJobCount`, `failedJobCount`, `builds`, `cache`, `queueBuild`, `runNextBuild`, `rescheduleFailedJob`, `cancelQueuedBuild`, `selectReadyJob`, `buildArtifacts` | `BuildCache`, `BuildJob`, `GameBuild` |
| `PerformanceBudget` | 5. `target_`, `minFps_`, `maxLoadMs_`, `maxMemoryBytes_`, `maxDrawCalls_` | `PerformanceBudget`, `target`, `minFps`, `maxLoadMs`, `maxMemoryBytes`, `maxDrawCalls`, `evaluatePerformance`, `rankBottlenecks` | `PlatformTarget` |

### Testing and releases

| Class | Fields | Declared methods | Field associations |
|---|---|---|---|
| `GameTestCase` | 9. `id_`, `title_`, `tags_`, `metric_`, `comparator_`, `lowerBound_`, `upperBound_`, `watchedPaths_`, `watchedAssetIds_` | `GameTestCase`, `id`, `title`, `tags`, `metric`, `operator==`, `isAffectedBy`, `judgeMeasurement`, `validateBounds` | — |
| `TestResult` | 5. `caseSpec_`, `value_`, `deviation_`, `passed_`, `measuredAt_` | `TestResult`, `caseSpec`, `value`, `deviation`, `passed`, `measuredAt`, `compareBaseline`, `normalizeDeviation` | `GameTestCase` |
| `TestRun` | 6. `id_`, `build_`, `plannedCases_`, `results_`, `startedAt_`, `finishedAt_` | `TestRun`, `id`, `build`, `buildReference`, `plannedCases`, `results`, `startedAt`, `finishedAt`, `recordMeasurement`, `finalizeTestRun`, `calculatePassRatio` | `GameBuild`, `GameTestCase`, `TestResult` |
| `TestSuite` | 5. `id_`, `name_`, `cases_`, `requiredTags_`, `budget_` | `TestSuite`, `id`, `budget`, `cases`, `registerCase`, `selectTestsForChanges`, `planTestRun` | `GameTestCase`, `PerformanceBudget` |
| `BugReport` | 8. `id_`, `title_`, `severity_`, `status_`, `openedOnBuild_`, `regressionCase_`, `fixTask_`, `verifiedBuild_` | `BugReport` (2 overloads), `operator=`, `id`, `title`, `severity`, `status`, `openedOnBuild`, `regressionCase`, `fixTask`, `verifiedBuild`, `attachFixTask`, `verifyFix`, `reopenOnRegression`, `regressionResult` | `DevTask`, `GameBuild`, `GameTestCase` |
| `BugTracker` | 4. `projectId_`, `reports_`, `blockingSeverities_`, `severityWeights_` | `BugTracker` (2 overloads), `operator=`, `projectId`, `reportCount`, `fileFromFailure`, `findReleaseBlockers`, `weight` | `BugReport` |
| `ReleaseGate` | 5. `id_`, `requiredCaseIds_`, `minPassRatio_`, `requireNoBlockingBugs_`, `requirePerformanceBudget_` | `ReleaseGate`, `id`, `assessGate`, `inspectTestCoverage` | — |
| `ReleaseCandidate` | 6. `id_`, `version_`, `build_`, `runs_`, `gates_`, `status_` | `ReleaseCandidate`, `id`, `version`, `build`, `runs`, `gates`, `status`, `passedReleaseGates`, `attachEvidence`, `evaluateCandidate` | `GameBuild`, `ReleaseGate`, `TestRun` |
| `ReleaseRollout` | 8. `candidate_`, `exposurePercent_`, `stepPercent_`, `maxErrorRate_`, `sampleSize_`, `lastErrorRate_`, `minSampleSize_`, `status_` | `ReleaseRollout`, `candidate`, `exposurePercent`, `sampleSize`, `lastErrorRate`, `status`, `advanceRollout`, `pauseOnRegression`, `cancel` | `ReleaseCandidate` |
| `ReleaseChannel` | 10. `id_`, `projectId_`, `name_`, `stableCandidate_`, `history_`, `rollout_`, `maxInitialShare_`, `rolloutStepPercent_`, `maxErrorRate_`, `minSampleSize_` | `ReleaseChannel`, `id`, `projectId`, `name`, `stableCandidate`, `history`, `rollout`, `publishCandidate`, `applyRolloutObservations`, `rollbackChannel`, `hasPendingRollout`, `reserveHistory`, `promoteRollout` | `ReleaseCandidate`, `ReleaseRollout` |

## Domain behaviors

The list counts validation, calculations, and changes to model state. The tables above also list constructors, getters, and internal helpers.

- `GameStudio` (5) — `registerMember`, `openProject`, `allocateMember`, `weeklyCapacityReport`, `rebalanceAllocations`.
- `GameProject` (3) — `startSprint`, `planMilestone`, `checkReleaseReadiness`.
- `DevelopmentTeam` (3) — `assignTask`, `chooseReviewers`, `weeklyCapacity`.
- `TeamMember` (4) — `freeHours`, `bookTask`, `peakCommittedHours`, `releaseTask`.
- `Backlog` (4) — `registerTask`, `rankReadyTasks`, `reserveTasks`, `releaseTasks`.
- `DevTask` (3) — `addPrerequisite`, `startWork`, `completeTask`.
- `TaskDependency` (2) — `earliestStart`, `blocksStart`.
- `WorkLog` (3) — `postWork`, `splitHoursByDay`, `overlaps`.
- `Sprint` (2) — `forecastHours`, `closeSprint`.
- `Milestone` (2) — `forecastFinish`, `deadlineSlackDays`.

- `GameDesign` (8) — `registerLevel`, `registerQuest`, `setStartingLevel`, `setLevelOrder`, `setDesignFlags`, `advanceVersion`, `validatePlayableDesign`, `estimateCampaignMinutes`.
- `GameLevel` (5) — `registerZone`, `connectZones`, `shortestRoute`, `findUnreachableZones`, `findCriticalConnections`.
- `LevelZone` (3) — `registerEncounter`, `placeSpawnPoint`, `validateSpawnCapacity`.
- `ZoneConnection` (2) — `allowsTraversal`, `arrivalMinute`.
- `EnemyArchetype` (2) — `statsAtDifficulty`, `estimateDefeatSeconds`.
- `SpawnPoint` (4) — `reserveSpawns`, `nextAvailableSecond`, `availableSlots`, `resetReservations`.
- `Encounter` (3) — `planWaves`, `verifyThreatBudget`, `estimateDuration`.
- `Quest` (5) — `registerObjective`, `orderObjectives`, `applyProgress`, `claimRewards`, `completedObjectives`.
- `QuestObjective` (2) — `acceptEvent`, `remainingEvents`.
- `RewardTable` (3) — `rollRewards`, `expectedQuantity`, `totalWeight`.

- `GameAsset` (3) — `registerRevision`, `approveRevision`, `compareRevisions`.
- `TextureAsset` (2) — `estimateTextureMemory`, `fitTextureDimensions`.
- `AudioAsset` (2) — `estimatePcmBytes`, `fitAudioBitrate`.
- `AssetRevision` (3) — `hashContent`, `verifyContent`, `repack`.
- `AssetDependency` (2) — `acceptsRevision`, `mergeVersionRequirements`.
- `AssetBudget` (2) — `checkCatalogBudget`, `recommendSpaceSavings`.
- `AssetCatalog` (4) — `registerAsset`, `linkAssets`, `resolveAssetVersions`, `planAssetRemoval`.
- `Prefab` (2) — `instantiate`, `estimatePrefabBytes`.
- `Scene` (2) — `placeObject`, `collectSceneAssetIds`.
- `SceneObject` (2) — `collidesWith`, `moveWithinScene`.

- `PlatformTarget` (2) — `checkInstallability`, `suggestFeatures`.
- `BuildProfile` (2) — `validateForTarget`, `makeProfileFingerprint`.
- `SourceRevision` (2) — `diffSourceFiles`, `verifySourceHash`.
- `BuildManifest` (5) — `capture`, `calculateBuildKey`, `diffManifest`, `makePackage`, `verifySnapshot`.
- `BuildArtifact` (4) — `verifyArtifact`, `splitArtifact`, `verifyBundle`, `bundleSize`.
- `BuildCache` (2) — `reuseArtifacts`, `cacheArtifacts`.
- `BuildJob` (3) — `isReady`, `beginBuild`, `finishBuildAttempt`.
- `GameBuild` (2) — `verifyBuildIntegrity`, `compareBuildSize`.
- `BuildPipeline` (4) — `queueBuild`, `runNextBuild`, `rescheduleFailedJob`, `cancelQueuedBuild`.
- `PerformanceBudget` (2) — `evaluatePerformance`, `rankBottlenecks`.

- `GameTestCase` (2) — `isAffectedBy`, `judgeMeasurement`.
- `TestResult` (2) — `compareBaseline`, `normalizeDeviation`.
- `TestRun` (3) — `recordMeasurement`, `finalizeTestRun`, `calculatePassRatio`.
- `TestSuite` (3) — `registerCase`, `selectTestsForChanges`, `planTestRun`.
- `BugReport` (3) — `attachFixTask`, `verifyFix`, `reopenOnRegression`.
- `BugTracker` (2) — `fileFromFailure`, `findReleaseBlockers`.
- `ReleaseGate` (2) — `assessGate`, `inspectTestCoverage`.
- `ReleaseCandidate` (2) — `attachEvidence`, `evaluateCandidate`.
- `ReleaseRollout` (2) — `advanceRollout`, `pauseOnRegression`.
- `ReleaseChannel` (3) — `publishCandidate`, `applyRolloutObservations`, `rollbackChannel`.

## Custom exceptions

The hierarchy is declared in [`include/exceptions.h`](include/exceptions.h). The 17 specific exceptions derive from `GameDevError`.

| Class | Condition |
|---|---|
| `GameDevError` | Base class for domain errors |
| `ProjectConflictError` | A project object has conflicting ownership, an invalid identifier, or a duplicate registration |
| `CapacityExceededError` | Available team hours, sprint capacity, or reviewer availability cannot meet the requirement |
| `DependencyCycleError` | A prerequisite or resource dependency would introduce a cycle |
| `TaskTransitionError` | A task cannot move to the requested state because of its status, prerequisites, or missing approvals |
| `InvalidWorkLogError` | A log has an invalid interval, overlaps prior work, or uses the wrong assignee |
| `UnreachableZoneError` | A route or campaign reference points to an invalid or unreachable zone or level |
| `SpawnCapacityError` | Spawn settings, capacity, or encounter limits prevent a valid encounter plan |
| `QuestRewardError` | A quest objective or reward configuration is invalid, or the reward cannot be claimed |
| `InvalidAssetRevisionError` | A revision, format, content, or dependency fails asset validation |
| `AssetBudgetExceededError` | Selected assets exceed a catalog or platform resource budget |
| `ScenePlacementError` | A scene object is invalid, overlaps another object, or exceeds scene bounds or capacity |
| `InvalidBuildProfileError` | A target, feature set, or build option violates the platform rules |
| `BuildIntegrityError` | Source paths, build metadata, artifacts, or checksums fail integrity validation |
| `BuildJobStateError` | A build job cannot start, finish, retry, or cancel in its current state |
| `InvalidTestEvidenceError` | A test measurement, run, build reference, or regression result is invalid or incomplete |
| `ReleaseBlockedError` | A candidate fails release gates, the channel disallows publication, or no eligible rollback exists |
| `RolloutSampleError` | A rollout policy or observation sample has invalid counts or limits |
