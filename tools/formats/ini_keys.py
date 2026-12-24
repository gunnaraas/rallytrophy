"""The key tables of the configuration files, as the ConfigKey arrays of src/ define them (name:type, in source order).
Types: s string, i int, f float, 2/3/4 vectors of floats."""
SOURCE = {
    "language": "src/language.cpp g_languageKeys",
    "waterfall": "src/unk_40c790.cpp g_waterfallKeys",
    "river": "src/unk_40c790.cpp g_riverKeys",
    "lake": "src/unk_40c790.cpp g_lakeKeys",
    "flare": "src/unk_40c790.cpp FlareKeys",
    "stage": "src/unk_411170.cpp g_stageIniKeys",
    "stagetimes": "src/unk_411170.cpp g_stageTimesKeys",
    "ambient": "src/unk_414fe0.cpp AmbientKeys",
    "surfacesound": "src/unk_414fe0.cpp SurfaceKeys",
    "carinfo": "src/unk_420490.cpp g_carInfoKeys",
    "carmenu": "src/unk_420490.cpp g_carMenuKeys",
    "controlmenu": "src/unk_4243b0.cpp g_controlMenuKeys",
    "gamemodemenu": "src/unk_4266c0.cpp g_gameMenuKeys",
    "gamesettingsmenu": "src/unk_427600.cpp g_gameSettingsMenuKeys",
    "graphicsmenu": "src/unk_4295c0.cpp g_graphicsMenuKeys",
    "mainmenu": "src/unk_4303e0.cpp g_mainMenuKeys",
    "sounds3d": "src/unk_4303e0.cpp g_soundsKeys",
    "game": "src/unk_4303e0.cpp G9_GameIniKeys",
    "demo": "src/unk_4303e0.cpp G9_DemoKeys",
    "optionsmenu": "src/unk_43c590.cpp g_optionsMenuKeys",
    "racemenu": "src/unk_43f9e0.cpp g_raceMenuKeys",
    "trackinfo": "src/unk_441370.cpp g_trackInfoKeys",
    "rallymenu": "src/unk_441370.cpp g_rallyMenuKeys",
    "repairtimes": "src/unk_445e80.cpp SMA_Keys",
    "soundmenu": "src/unk_450ee0.cpp g_soundMenuKeys",
    "camera": "src/unk_4563e0.cpp G3CameraKeys",
    "car": "src/unk_45e480.cpp CarIniKeys",
    "tires": "src/unk_45e480.cpp TireKeys",
    "tyredynamics": "src/unk_465e90.cpp TyreKeys",
    "carsounds": "src/unk_4666a0.cpp SoundKeys",
    "engine": "src/unk_46a8a0.cpp DrivetrainKeys",
    "cpu": "src/unk_490950.cpp g_cpuKeys",
    "video": "src/unk_491fb0.cpp g_videoKeys",
    "input": "src/unk_495640.cpp g_inputKeys",
    "ai": "src/unk_49b8e0.cpp g_aiKeys",
}

TABLES = {
    "language": """
        NumLanguages:i LanguageName01:s LanguageInitials01:s LanguageId01:i LanguageName02:s LanguageInitials02:s
        LanguageId02:i LanguageName03:s LanguageInitials03:s LanguageId03:i LanguageName04:s LanguageInitials04:s
        LanguageId04:i LanguageName05:s LanguageInitials05:s LanguageId05:i LanguageName06:s LanguageInitials06:s
        LanguageId06:i LanguageName07:s LanguageInitials07:s LanguageId07:i LanguageName08:s LanguageInitials08:s
        LanguageId08:i LanguageName09:s LanguageInitials09:s LanguageId09:i LanguageName10:s LanguageInitials10:s
        LanguageId10:i LanguageName11:s LanguageInitials11:s LanguageId11:i LanguageName12:s LanguageInitials12:s
        LanguageId12:i LanguageName13:s LanguageInitials13:s LanguageId13:i LanguageName14:s LanguageInitials14:s
        LanguageId14:i LanguageName15:s LanguageInitials15:s LanguageId15:i LanguageName16:s LanguageInitials16:s
        LanguageId16:i LanguageName17:s LanguageInitials17:s LanguageId17:i LanguageName18:s LanguageInitials18:s
        LanguageId18:i LanguageName19:s LanguageInitials19:s LanguageId19:i LanguageName20:s LanguageInitials20:s
        LanguageId20:i
    """,
    "waterfall": """
        Fx1UVScale:2 Fx1UVSpeed:2 Fx2UVScale:2 Fx2UVSpeed:2
    """,
    "river": """
        Fx1UVScale:2 Fx1UVSpeed:2
    """,
    "lake": """
        FxAnimSpeed:f FxUVScale:2 Fx1UVSpeed:2 Fx2UVSpeed:2
    """,
    "flare": """
        GlowMap:s GlowSize:f NumberOfRings:i Ring00Map:s Ring00SizeSharpness:2 Ring00ScaleLocRot:3 Ring01Map:s
        Ring01SizeSharpness:2 Ring01ScaleLocRot:3 Ring02Map:s Ring02SizeSharpness:2 Ring02ScaleLocRot:3 Ring03Map:s
        Ring03SizeSharpness:2 Ring03ScaleLocRot:3 Ring04Map:s Ring04SizeSharpness:2 Ring04ScaleLocRot:3 Ring05Map:s
        Ring05SizeSharpness:2 Ring05ScaleLocRot:3 Ring06Map:s Ring06SizeSharpness:2 Ring06ScaleLocRot:3 Ring07Map:s
        Ring07SizeSharpness:2 Ring07ScaleLocRot:3 Ring08Map:s Ring08SizeSharpness:2 Ring08ScaleLocRot:3 Ring09Map:s
        Ring09SizeSharpness:2 Ring09ScaleLocRot:3 Ring10Map:s Ring10SizeSharpness:2 Ring10ScaleLocRot:3 Ring11Map:s
        Ring11SizeSharpness:2 Ring11ScaleLocRot:3 Ring12Map:s Ring12SizeSharpness:2 Ring12ScaleLocRot:3 Ring13Map:s
        Ring13SizeSharpness:2 Ring13ScaleLocRot:3 Ring14Map:s Ring14SizeSharpness:2 Ring14ScaleLocRot:3 Ring15Map:s
        Ring15SizeSharpness:2 Ring15ScaleLocRot:3
    """,
    "stage": """
        AnimalSpeed:2 AnimalAnimationSpeed:f AnimalPropability:f AnimalActivateDistance:f AnimalScareDistance:f
        FlareAlphaScale:f LensFlare:i LensFlareSettings:s WeatherEffect:i FogMode:i FogColor:3 FogRange:2
        FogDensity:f DriveLightIntensity:f AmbientColor:3 SunColorStatic:3 SunColorDynamic:3 ShadowRange:2
        ShadowScale:2 ParticleColor:4 SkidMarkColor:3 InteriorWindowColor:4 SplashRate1:f SplashRate2:f
        SplashRate3:f SplashRate4:f SplashColor1:4 SplashColor2:4 SplashColor3:4 SplashColor4:4 R0Dynamics:i
        R0Elasticity:f R0BodyFriction:f R0Roughness:f R0Sparks:i R0Splash:i R0Skidmark:i R0Effect1:i R0Effect2:i
        R0Damage:f R0Reset:i R0ForceRange:2 R1Dynamics:i R1Elasticity:f R1BodyFriction:f R1Roughness:f R1Sparks:i
        R1Splash:i R1Skidmark:i R1Effect1:i R1Effect2:i R1Damage:f R1Reset:i R1ForceRange:2 R2Dynamics:i
        R2Elasticity:f R2BodyFriction:f R2Roughness:f R2Sparks:i R2Splash:i R2Skidmark:i R2Effect1:i R2Effect2:i
        R2Damage:f R2Reset:i R2ForceRange:2 R3Dynamics:i R3Elasticity:f R3BodyFriction:f R3Roughness:f R3Sparks:i
        R3Splash:i R3Skidmark:i R3Effect1:i R3Effect2:i R3Damage:f R3Reset:i R3ForceRange:2 R4Dynamics:i
        R4Elasticity:f R4BodyFriction:f R4Roughness:f R4Sparks:i R4Splash:i R4Skidmark:i R4Effect1:i R4Effect2:i
        R4Damage:f R4Reset:i R4ForceRange:2 T0Dynamics:i T0Elasticity:f T0BodyFriction:f T0Roughness:f T0Sparks:i
        T0Splash:i T0Skidmark:i T0Effect1:i T0Effect2:i T0Damage:f T0Reset:i T0ForceRange:2 T1Dynamics:i
        T1Elasticity:f T1BodyFriction:f T1Roughness:f T1Sparks:i T1Splash:i T1Skidmark:i T1Effect1:i T1Effect2:i
        T1Damage:f T1Reset:i T1ForceRange:2 T2Dynamics:i T2Elasticity:f T2BodyFriction:f T2Roughness:f T2Sparks:i
        T2Splash:i T2Skidmark:i T2Effect1:i T2Effect2:i T2Damage:f T2Reset:i T2ForceRange:2 T3Dynamics:i
        T3Elasticity:f T3BodyFriction:f T3Roughness:f T3Sparks:i T3Splash:i T3Skidmark:i T3Effect1:i T3Effect2:i
        T3Damage:f T3Reset:i T3ForceRange:2 T4Dynamics:i T4Elasticity:f T4BodyFriction:f T4Roughness:f T4Sparks:i
        T4Splash:i T4Skidmark:i T4Effect1:i T4Effect2:i T4Damage:f T4Reset:i T4ForceRange:2 T5Dynamics:i
        T5Elasticity:f T5BodyFriction:f T5Roughness:f T5Sparks:i T5Splash:i T5Skidmark:i T5Effect1:i T5Effect2:i
        T5Damage:f T5Reset:i T5ForceRange:2 T6Dynamics:i T6Elasticity:f T6BodyFriction:f T6Roughness:f T6Sparks:i
        T6Splash:i T6Skidmark:i T6Effect1:i T6Effect2:i T6Damage:f T6Reset:i T6ForceRange:2 T7Dynamics:i
        T7Elasticity:f T7BodyFriction:f T7Roughness:f T7Sparks:i T7Splash:i T7Skidmark:i T7Effect1:i T7Effect2:i
        T7Damage:f T7Reset:i T7ForceRange:2 T8Dynamics:i T8Elasticity:f T8BodyFriction:f T8Roughness:f T8Sparks:i
        T8Splash:i T8Skidmark:i T8Effect1:i T8Effect2:i T8Damage:f T8Reset:i T8ForceRange:2 T9Dynamics:i
        T9Elasticity:f T9BodyFriction:f T9Roughness:f T9Sparks:i T9Splash:i T9Skidmark:i T9Effect1:i T9Effect2:i
        T9Damage:f T9Reset:i T9ForceRange:2 S0Dynamics:i S0Elasticity:f S0BodyFriction:f S0Roughness:f S0Sparks:i
        S0Splash:i S0Skidmark:i S0Effect1:i S0Effect2:i S0Damage:f S0Reset:i S0ForceRange:2 S1Dynamics:i
        S1Elasticity:f S1BodyFriction:f S1Roughness:f S1Sparks:i S1Splash:i S1Skidmark:i S1Effect1:i S1Effect2:i
        S1Damage:f S1Reset:i S1ForceRange:2 S2Dynamics:i S2Elasticity:f S2BodyFriction:f S2Roughness:f S2Sparks:i
        S2Splash:i S2Skidmark:i S2Effect1:i S2Effect2:i S2Damage:f S2Reset:i S2ForceRange:2 S3Dynamics:i
        S3Elasticity:f S3BodyFriction:f S3Roughness:f S3Sparks:i S3Splash:i S3Skidmark:i S3Effect1:i S3Effect2:i
        S3Damage:f S3Reset:i S3ForceRange:2 S4Dynamics:i S4Elasticity:f S4BodyFriction:f S4Roughness:f S4Sparks:i
        S4Splash:i S4Skidmark:i S4Effect1:i S4Effect2:i S4Damage:f S4Reset:i S4ForceRange:2 R0Sound:s R1Sound:s
        R2Sound:s R3Sound:s R4Sound:s T0Sound:s T1Sound:s T2Sound:s T3Sound:s T4Sound:s T5Sound:s T6Sound:s
        T7Sound:s T8Sound:s T9Sound:s
    """,
    "stagetimes": """
        CommentTimesNovice:3 CommentTimesIntermediate:3 CommentTimesExpert:3 CommentTimesFTCNovice:3
        CommentTimesFTCIntermediate:3 CommentTimesFTCExpert:3 CPUSplit0:3 CPUSplit1:3 CPUSplit2:3 CPUSplit3:3
        CPUSplit4:3 CPUSplit5:3 CPUSplit6:3 CPUSplit7:3 CPUSplit8:3 CPUSplit9:3 CPUFTCSplit0:3 CPUFTCSplit1:3
        CPUFTCSplit2:3 CPUFTCSplit3:3 CPUFTCSplit4:3 CPUFTCSplit5:3 CPUFTCSplit6:3 CPUFTCSplit7:3 CPUFTCSplit8:3
        CPUFTCSplit9:3
    """,
    "ambient": """
        AmbientSound:s AmbientVolume:i NumberOfEvents:i Event1File:s Event1Volume:2 Event1Delay:2 Event2File:s
        Event2Volume:2 Event2Delay:2 Event3File:s Event3Volume:2 Event3Delay:2 Event4File:s Event4Volume:2
        Event4Delay:2 Event5File:s Event5Volume:2 Event5Delay:2 Event6File:s Event6Volume:2 Event6Delay:2
        Event7File:s Event7Volume:2 Event7Delay:2 Event8File:s Event8Volume:2 Event8Delay:2
    """,
    "surfacesound": """
        Roll:s RollPitchRange:2 RollPitchMinMax:2 RollVolumeRange:2 RollVolumeMinMax:2 RollAttenuation:2 Ground:s
        GroundPitchRange:2 GroundPitchMinMax:2 GroundVolumeRange:2 GroundVolumeMinMax:2 GroundAttenuation:2 Slide:s
        SlidePitchRange:2 SlidePitchMinMax:2 SlideVolumeRange:2 SlideVolumeMinMax:2 SlideAttenuation:2 Brake:s
        BrakePitchRange:2 BrakePitchMinMax:2 BrakeVolumeRange:2 BrakeVolumeMinMax:2 BrakeAttenuation:2 Acc:s
        AccPitchRange:2 AccPitchMinMax:2 AccVolumeRange:2 AccVolumeMinMax:2 AccAttenuation:2
    """,
    "carinfo": """
        Name:s FullName:s Year:i EngineCyl:i EngineCC:i Power:i Transmission:i Length:i Width:i Height:i Weight:i
    """,
    "carmenu": """
        CarSelectionText_UpperLeft:2 CarSelectionText_LowerRight:2 TransmissionSelectionText_UpperLeft:2
        TransmissionSelectionText_LowerRight:2 ContinueText_UpperLeft:2 ContinueText_LowerRight:2
        BackText_UpperLeft:2 BackText_LowerRight:2 CarSelectionArrow1_UpperLeft:2 CarSelectionArrow1_LowerRight:2
        CarSelectionArrow2_UpperLeft:2 CarSelectionArrow2_LowerRight:2 TransmissionSelectionArrow1_UpperLeft:2
        TransmissionSelectionArrow1_LowerRight:2 TransmissionSelectionArrow2_UpperLeft:2
        TransmissionSelectionArrow2_LowerRight:2
    """,
    "controlmenu": """
        ConfigureControllersText_UpperLeft:2 ConfigureControllersText_LowerRight:2
        ForceFeedbackStateText_UpperLeft:2 ForceFeedbackStateText_LowerRight:2 ForceFeedbackLevelText_UpperLeft:2
        ForceFeedbackLevelText_LowerRight:2 SaturationLevelText_UpperLeft:2 SaturationLevelText_LowerRight:2
        DeadzoneLevelText_UpperLeft:2 DeadzoneLevelText_LowerRight:2 BackText_UpperLeft:2 BackText_LowerRight:2
        ForceFeedbackStateArrow1_UpperLeft:2 ForceFeedbackStateArrow1_LowerRight:2
        ForceFeedbackStateArrow2_UpperLeft:2 ForceFeedbackStateArrow2_LowerRight:2
        ForceFeedbackLevelArrow1_UpperLeft:2 ForceFeedbackLevelArrow1_LowerRight:2
        ForceFeedbackLevelArrow2_UpperLeft:2 ForceFeedbackLevelArrow2_LowerRight:2 SaturationLevelArrow1_UpperLeft:2
        SaturationLevelArrow1_LowerRight:2 SaturationLevelArrow2_UpperLeft:2 SaturationLevelArrow2_LowerRight:2
        DeadzoneLevelArrow1_UpperLeft:2 DeadzoneLevelArrow1_LowerRight:2 DeadzoneLevelArrow2_UpperLeft:2
        DeadzoneLevelArrow2_LowerRight:2
    """,
    "gamemodemenu": """
        ChampionshipText_UpperLeft:2 ChampionshipText_LowerRight:2 SingleRaceText_UpperLeft:2
        SingleRaceText_LowerRight:2 SingleStageText_UpperLeft:2 SingleStageText_LowerRight:2
        TimeTrialText_UpperLeft:2 TimeTrialText_LowerRight:2 BackText_UpperLeft:2 BackText_LowerRight:2
    """,
    "gamesettingsmenu": """
        PlayersText_UpperLeft:2 PlayersText_LowerRight:2 DifficultyText_UpperLeft:2 DifficultyText_LowerRight:2
        LapsText_UpperLeft:2 LapsText_LowerRight:2 LoadGameText_UpperLeft:2 LoadGameText_LowerRight:2
        ContinueText_UpperLeft:2 ContinueText_LowerRight:2 BackText_UpperLeft:2 BackText_LowerRight:2
        PlayersArrow1_UpperLeft:2 PlayersArrow1_LowerRight:2 PlayersArrow2_UpperLeft:2 PlayersArrow2_LowerRight:2
        DifficultyArrow1_UpperLeft:2 DifficultyArrow1_LowerRight:2 DifficultyArrow2_UpperLeft:2
        DifficultyArrow2_LowerRight:2 LapsArrow1_UpperLeft:2 LapsArrow1_LowerRight:2 LapsArrow2_UpperLeft:2
        LapsArrow2_LowerRight:2
    """,
    "graphicsmenu": """
        ViewDistanceText_UpperLeft:2 ViewDistanceText_LowerRight:2 TrackDetailText_UpperLeft:2
        TrackDetailText_LowerRight:2 AlphaBlendingText_UpperLeft:2 AlphaBlendingText_LowerRight:2
        FogText_UpperLeft:2 FogText_LowerRight:2 ReflectionsText_UpperLeft:2 ReflectionsText_LowerRight:2
        EffectDetailText_UpperLeft:2 EffectDetailText_LowerRight:2 ShadowDetailText_UpperLeft:2
        ShadowDetailText_LowerRight:2 OpponentDetailText_UpperLeft:2 OpponentDetailText_LowerRight:2
        BackText_UpperLeft:2 BackText_LowerRight:2 ViewDistanceArrow1_UpperLeft:2 ViewDistanceArrow1_LowerRight:2
        ViewDistanceArrow2_UpperLeft:2 ViewDistanceArrow2_LowerRight:2 TrackDetailArrow1_UpperLeft:2
        TrackDetailArrow1_LowerRight:2 TrackDetailArrow2_UpperLeft:2 TrackDetailArrow2_LowerRight:2
        AlphaBlendingArrow1_UpperLeft:2 AlphaBlendingArrow1_LowerRight:2 AlphaBlendingArrow2_UpperLeft:2
        AlphaBlendingArrow2_LowerRight:2 FogArrow1_UpperLeft:2 FogArrow1_LowerRight:2 FogArrow2_UpperLeft:2
        FogArrow2_LowerRight:2 ReflectionsArrow1_UpperLeft:2 ReflectionsArrow1_LowerRight:2
        ReflectionsArrow2_UpperLeft:2 ReflectionsArrow2_LowerRight:2 EffectDetailArrow1_UpperLeft:2
        EffectDetailArrow1_LowerRight:2 EffectDetailArrow2_UpperLeft:2 EffectDetailArrow2_LowerRight:2
        ShadowDetailArrow1_UpperLeft:2 ShadowDetailArrow1_LowerRight:2 ShadowDetailArrow2_UpperLeft:2
        ShadowDetailArrow2_LowerRight:2 OpponentDetailArrow1_UpperLeft:2 OpponentDetailArrow1_LowerRight:2
        OpponentDetailArrow2_UpperLeft:2 OpponentDetailArrow2_LowerRight:2
    """,
    "mainmenu": """
        RallyText_UpperLeft:2 RallyText_LowerRight:2 ArcadeText_UpperLeft:2 ArcadeText_LowerRight:2
        NetworkText_UpperLeft:2 NetworkText_LowerRight:2 OptionsText_UpperLeft:2 OptionsText_LowerRight:2
        HighScoreText_UpperLeft:2 HighScoreText_LowerRight:2 ReplayText_UpperLeft:2 ReplayText_LowerRight:2
        QuitText_UpperLeft:2 QuitText_LowerRight:2
    """,
    "sounds3d": """
        Sfx00File:s Sfx00Height:f Sfx00Volume:i Sfx00Attenuation:2 Sfx01File:s Sfx01Height:f Sfx01Volume:i
        Sfx01Attenuation:2 Sfx02File:s Sfx02Height:f Sfx02Volume:i Sfx02Attenuation:2 Sfx03File:s Sfx03Height:f
        Sfx03Volume:i Sfx03Attenuation:2 Sfx04File:s Sfx04Height:f Sfx04Volume:i Sfx04Attenuation:2 Sfx05File:s
        Sfx05Height:f Sfx05Volume:i Sfx05Attenuation:2 Sfx06File:s Sfx06Height:f Sfx06Volume:i Sfx06Attenuation:2
        Sfx07File:s Sfx07Height:f Sfx07Volume:i Sfx07Attenuation:2 Sfx08File:s Sfx08Height:f Sfx08Volume:i
        Sfx08Attenuation:2 Sfx09File:s Sfx09Height:f Sfx09Volume:i Sfx09Attenuation:2 Sfx10File:s Sfx10Height:f
        Sfx10Volume:i Sfx10Attenuation:2 Sfx11File:s Sfx11Height:f Sfx11Volume:i Sfx11Attenuation:2 Sfx12File:s
        Sfx12Height:f Sfx12Volume:i Sfx12Attenuation:2 Sfx13File:s Sfx13Height:f Sfx13Volume:i Sfx13Attenuation:2
        Sfx14File:s Sfx14Height:f Sfx14Volume:i Sfx14Attenuation:2 Sfx15File:s Sfx15Height:f Sfx15Volume:i
        Sfx15Attenuation:2 Sfx16File:s Sfx16Height:f Sfx16Volume:i Sfx16Attenuation:2 Sfx17File:s Sfx17Height:f
        Sfx17Volume:i Sfx17Attenuation:2 Sfx18File:s Sfx18Height:f Sfx18Volume:i Sfx18Attenuation:2 Sfx19File:s
        Sfx19Height:f Sfx19Volume:i Sfx19Attenuation:2 Sfx20File:s Sfx20Height:f Sfx20Volume:i Sfx20Attenuation:2
        Sfx21File:s Sfx21Height:f Sfx21Volume:i Sfx21Attenuation:2 Sfx22File:s Sfx22Height:f Sfx22Volume:i
        Sfx22Attenuation:2 Sfx23File:s Sfx23Height:f Sfx23Volume:i Sfx23Attenuation:2 Sfx24File:s Sfx24Height:f
        Sfx24Volume:i Sfx24Attenuation:2 Sfx25File:s Sfx25Height:f Sfx25Volume:i Sfx25Attenuation:2 Sfx26File:s
        Sfx26Height:f Sfx26Volume:i Sfx26Attenuation:2 Sfx27File:s Sfx27Height:f Sfx27Volume:i Sfx27Attenuation:2
        Sfx28File:s Sfx28Height:f Sfx28Volume:i Sfx28Attenuation:2 Sfx29File:s Sfx29Height:f Sfx29Volume:i
        Sfx29Attenuation:2 Sfx30File:s Sfx30Height:f Sfx30Volume:i Sfx30Attenuation:2 Sfx31File:s Sfx31Height:f
        Sfx31Volume:i Sfx31Attenuation:2
    """,
    "game": """
        NumberOfCars:i NumberOfTracks:i TorqueMultiplier:f DefaultMusicVolume:i ResetTimeAir:f ResetTimeJam:f
        ResetTimeOutOfTrack:f ResetTimeIllegal1:f ResetTimeIllegal2:f CPUGapsNovice:f CPUGapsIntermediate:f
        CPUGapsExpert:f
    """,
    "demo": """
        Demo1Car:i Demo1Track:i Demo1Stage:i Demo2Car:i Demo2Track:i Demo2Stage:i Demo3Car:i Demo3Track:i
        Demo3Stage:i
    """,
    "optionsmenu": """
        RaceText_UpperLeft:2 RaceText_LowerRight:2 GraphicsText_UpperLeft:2 GraphicsText_LowerRight:2
        SoundAndMusicText_UpperLeft:2 SoundAndMusicText_LowerRight:2 ControlsText_UpperLeft:2
        ControlsText_LowerRight:2 MultiplayerText_UpperLeft:2 MultiplayerText_LowerRight:2 BackText_UpperLeft:2
        BackText_LowerRight:2
    """,
    "racemenu": """
        UnitsText_UpperLeft:2 UnitsText_LowerRight:2 GhostCarText_UpperLeft:2 GhostCarText_LowerRight:2
        WildlifeText_UpperLeft:2 WildlifeText_LowerRight:2 PaceNotesText_UpperLeft:2 PaceNotesText_LowerRight:2
        BackText_UpperLeft:2 BackText_LowerRight:2 UnitsArrow1_UpperLeft:2 UnitsArrow1_LowerRight:2
        UnitsArrow2_UpperLeft:2 UnitsArrow2_LowerRight:2 GhostCarArrow1_UpperLeft:2 GhostCarArrow1_LowerRight:2
        GhostCarArrow2_UpperLeft:2 GhostCarArrow2_LowerRight:2 WildlifeArrow1_UpperLeft:2
        WildlifeArrow1_LowerRight:2 WildlifeArrow2_UpperLeft:2 WildlifeArrow2_LowerRight:2
        PaceNotesArrow1_UpperLeft:2 PaceNotesArrow1_LowerRight:2 PaceNotesArrow2_UpperLeft:2
        PaceNotesArrow2_LowerRight:2
    """,
    "trackinfo": """
        NumberOfStages:i NumberOfNoviceStages:i NumberOfIntermediateStages:i NumberOfExpertStages:i
        NumberOfArcadeStages:i FirstArcadeStage:i Stage1Length:f Stage1Time:i Stage1Surface1Type:i
        Stage1Surface1Amount:i Stage1Surface2Type:i Stage1Surface2Amount:i Stage2Length:f Stage2Time:i
        Stage2Surface1Type:i Stage2Surface1Amount:i Stage2Surface2Type:i Stage2Surface2Amount:i Stage3Length:f
        Stage3Time:i Stage3Surface1Type:i Stage3Surface1Amount:i Stage3Surface2Type:i Stage3Surface2Amount:i
        Stage4Length:f Stage4Time:i Stage4Surface1Type:i Stage4Surface1Amount:i Stage4Surface2Type:i
        Stage4Surface2Amount:i Stage5Length:f Stage5Time:i Stage5Surface1Type:i Stage5Surface1Amount:i
        Stage5Surface2Type:i Stage5Surface2Amount:i Stage6Length:f Stage6Time:i Stage6Surface1Type:i
        Stage6Surface1Amount:i Stage6Surface2Type:i Stage6Surface2Amount:i Stage7Length:f Stage7Time:i
        Stage7Surface1Type:i Stage7Surface1Amount:i Stage7Surface2Type:i Stage7Surface2Amount:i Stage8Length:f
        Stage8Time:i Stage8Surface1Type:i Stage8Surface1Amount:i Stage8Surface2Type:i Stage8Surface2Amount:i
        Stage9Length:f Stage9Time:i Stage9Surface1Type:i Stage9Surface1Amount:i Stage9Surface2Type:i
        Stage9Surface2Amount:i Stage10Length:f Stage10Time:i Stage10Surface1Type:i Stage10Surface1Amount:i
        Stage10Surface2Type:i Stage10Surface2Amount:i
    """,
    "rallymenu": """
        CountryText_UpperLeft:2 CountryText_LowerRight:2 SpecialStageText_UpperLeft:2 SpecialStageText_LowerRight:2
        ContinueText_UpperLeft:2 ContinueText_LowerRight:2 BackText_UpperLeft:2 BackText_LowerRight:2
        CountryArrow1_UpperLeft:2 CountryArrow1_LowerRight:2 CountryArrow2_UpperLeft:2 CountryArrow2_LowerRight:2
        SpecialStageArrow1_UpperLeft:2 SpecialStageArrow1_LowerRight:2 SpecialStageArrow2_UpperLeft:2
        SpecialStageArrow2_LowerRight:2
    """,
    "repairtimes": """
        TuneTime_Tyres:i TuneTime_Gearbox:i TuneTime_Suspension:i TuneTime_BrakeBalance:i TuneTime_Steering:i
        RepairTime_Body:i RepairTime_Gearbox:i RepairTime_Engine:i RepairTime_Driveshaft:i RepairTime_Brakes:i
        RepairTime_Suspension:i RepairTime_Steering:i
    """,
    "soundmenu": """
        EngineText_UpperLeft:2 EngineText_LowerRight:2 SoundEffectsText_UpperLeft:2 SoundEffectsText_LowerRight:2
        SpeechText_UpperLeft:2 SpeechText_LowerRight:2 MusicText_UpperLeft:2 MusicText_LowerRight:2
        MenuMusicText_UpperLeft:2 MenuMusicText_LowerRight:2 CommentsText_UpperLeft:2 CommentsText_LowerRight:2
        BackText_UpperLeft:2 BackText_LowerRight:2 EngineArrow1_UpperLeft:2 EngineArrow1_LowerRight:2
        EngineArrow2_UpperLeft:2 EngineArrow2_LowerRight:2 SoundEffectsArrow1_UpperLeft:2
        SoundEffectsArrow1_LowerRight:2 SoundEffectsArrow2_UpperLeft:2 SoundEffectsArrow2_LowerRight:2
        SpeechArrow1_UpperLeft:2 SpeechArrow1_LowerRight:2 SpeechArrow2_UpperLeft:2 SpeechArrow2_LowerRight:2
        MusicArrow1_UpperLeft:2 MusicArrow1_LowerRight:2 MusicArrow2_UpperLeft:2 MusicArrow2_LowerRight:2
        MenuMusicArrow1_UpperLeft:2 MenuMusicArrow1_LowerRight:2 MenuMusicArrow2_UpperLeft:2
        MenuMusicArrow2_LowerRight:2
    """,
    "camera": """
        Camera1LookAt:3 Camera1Position:3 Camera1Stiffness:f Camera1Fov:f Camera2LookAt:3 Camera2Position:3
        Camera2Stiffness:f Camera2Fov:f Camera3LookAt:3 Camera3Position:3 Camera3Stiffness:f Camera3Fov:f
        Camera4LookAt:3 Camera4Position:3 Camera4Stiffness:f Camera4Fov:f Camera5LookAt:3 Camera5Position:3
        Camera5Stiffness:f Camera5Fov:f Camera6LookAt:3 Camera6Position:3 Camera6Stiffness:f Camera6Fov:f
        Camera7LookAt:3 Camera7Position:3 Camera7Stiffness:f Camera7Fov:f Camera8LookAt:3 Camera8Position:3
        Camera8Stiffness:f Camera8Fov:f Camera9LookAt:3 Camera9Position:3 Camera9Stiffness:f Camera9Fov:f
    """,
    "car": """
        WheelDisplacement:f WheelAligningTorqueLimits:2 OverlayMeterLocation:2 OverlaySpeedLocation:2
        OverlayGearLocation:2 OverlaySpeedSize:3 OverlayRpmLocation:2 OverlayRpmSize:3 OverlayRpmMax:f
        OverlaySpeedMax:f InteriorRpmMax:f InteriorSpeedMax:f DriverType:i InteriorLoc:3 BumperLoc:3 HoodLoc:3
        DriverLoc:3 CoDriverLoc:3 FFFrictionNominalLoad:f FFFrictionOffset:f FFCenteringNominalLoad:f
        FFCenteringOffset:f TrunkAngle:f HoodAngle:f TrunkMaxAngle:f HoodMaxAngle:f WiperAnimSpeed:f NumWipers:i
        WiperRadius:2 Wiper1Angle:2 Wiper2Angle:2 Wiper1Pivot:3 Wiper2Pivot:3 Reflection:f OpacityBias:f Mass:f
        MomentOfInertia:3 CenterOfMass:3 AeroDrag:3 AeroDragLoc:3 DownForceConst:f CenterOfDownForce:3 Damping:2
        DamageSpeedRange:2 DriveLightLocation:3 DriveLightColor:3 DriveLightAngle:f FrontFlareRadius:f
        FrontFlareSharpness:f FrontFlareAlphaMin:f RearFlareRadius:f RearFlareSharpness:f RearFlareAlphaMin:f
        BrakeFlareRadius:f BrakeFlareSharpness:f BrakeFlareAlphaMin:f ReverseFlareRadius:f ReverseFlareSharpness:f
        ReverseFlareAlphaMin:f FrontTraction:i RearTraction:i BrakeBalance:3 BrakeTorque:f HandBrakeTorque:f
        SteeringSpeeds:2 SteeringLimit:f SteeringReduction:f TireTurnAngleIn:f TireTurnAngleOut:f
        TireCenteringSpeed:f TireWidth:f TireRadius:f TireMass:f FrontTireMomentOfInertia:f
        RearTireMomentOfInertia:f SolidRearAxle:i FrontSuspensionMinLength:f FrontSuspensionMaxLength:f
        FrontSuspensionRestLength:3 FrontSuspensionConst:3 FrontRollBarStiffness:3 FrontBumpDamp:3
        FrontReboundDamp:3 RearSuspensionMinLength:f RearSuspensionMaxLength:f RearSuspensionRestLength:3
        RearSuspensionConst:3 RearRollBarStiffness:3 RearBumpDamp:3 RearReboundDamp:3 FrontBumperLength:f
        FrontBumperConst:f RearBumperLength:f RearBumperConst:f FrontCamberAngle:f RearCamberAngle:f
        FrontCamberTravelUp:f FrontCamberTravelDown:f RearCamberTravelUp:f RearCamberTravelDown:f
    """,
    "tires": """
        Tire0RollingResistance:f Tire0InducedDragCoeff:f Tire0PneumaticTrail:f Tire0PneumaticOffset:f
        Tire0ZStiffness:3 Tire0XStiffness:3 Tire0CStiffness:2 Tire0ZFriction:2 Tire0XFriction:2
        Tire1RollingResistance:f Tire1InducedDragCoeff:f Tire1PneumaticTrail:f Tire1PneumaticOffset:f
        Tire1ZStiffness:3 Tire1XStiffness:3 Tire1CStiffness:2 Tire1ZFriction:2 Tire1XFriction:2
        Tire2RollingResistance:f Tire2InducedDragCoeff:f Tire2PneumaticTrail:f Tire2PneumaticOffset:f
        Tire2ZStiffness:3 Tire2XStiffness:3 Tire2CStiffness:2 Tire2ZFriction:2 Tire2XFriction:2
        Tire3RollingResistance:f Tire3InducedDragCoeff:f Tire3PneumaticTrail:f Tire3PneumaticOffset:f
        Tire3ZStiffness:3 Tire3XStiffness:3 Tire3CStiffness:2 Tire3ZFriction:2 Tire3XFriction:2
        Tire4RollingResistance:f Tire4InducedDragCoeff:f Tire4PneumaticTrail:f Tire4PneumaticOffset:f
        Tire4ZStiffness:3 Tire4XStiffness:3 Tire4CStiffness:2 Tire4ZFriction:2 Tire4XFriction:2
    """,
    "tyredynamics": """
        Dyn00RollingResistance:f Dyn00InducedDragCoeff:f Dyn00PneumaticTrail:f Dyn00PneumaticOffset:f
        Dyn00ZStiffness:3 Dyn00XStiffness:3 Dyn00CStiffness:2 Dyn00ZFriction:2 Dyn00XFriction:2
        Dyn01RollingResistance:f Dyn01InducedDragCoeff:f Dyn01PneumaticTrail:f Dyn01PneumaticOffset:f
        Dyn01ZStiffness:3 Dyn01XStiffness:3 Dyn01CStiffness:2 Dyn01ZFriction:2 Dyn01XFriction:2
        Dyn02RollingResistance:f Dyn02InducedDragCoeff:f Dyn02PneumaticTrail:f Dyn02PneumaticOffset:f
        Dyn02ZStiffness:3 Dyn02XStiffness:3 Dyn02CStiffness:2 Dyn02ZFriction:2 Dyn02XFriction:2
        Dyn03RollingResistance:f Dyn03InducedDragCoeff:f Dyn03PneumaticTrail:f Dyn03PneumaticOffset:f
        Dyn03ZStiffness:3 Dyn03XStiffness:3 Dyn03CStiffness:2 Dyn03ZFriction:2 Dyn03XFriction:2
        Dyn04RollingResistance:f Dyn04InducedDragCoeff:f Dyn04PneumaticTrail:f Dyn04PneumaticOffset:f
        Dyn04ZStiffness:3 Dyn04XStiffness:3 Dyn04CStiffness:2 Dyn04ZFriction:2 Dyn04XFriction:2
        Dyn05RollingResistance:f Dyn05InducedDragCoeff:f Dyn05PneumaticTrail:f Dyn05PneumaticOffset:f
        Dyn05ZStiffness:3 Dyn05XStiffness:3 Dyn05CStiffness:2 Dyn05ZFriction:2 Dyn05XFriction:2
        Dyn06RollingResistance:f Dyn06InducedDragCoeff:f Dyn06PneumaticTrail:f Dyn06PneumaticOffset:f
        Dyn06ZStiffness:3 Dyn06XStiffness:3 Dyn06CStiffness:2 Dyn06ZFriction:2 Dyn06XFriction:2
        Dyn07RollingResistance:f Dyn07InducedDragCoeff:f Dyn07PneumaticTrail:f Dyn07PneumaticOffset:f
        Dyn07ZStiffness:3 Dyn07XStiffness:3 Dyn07CStiffness:2 Dyn07ZFriction:2 Dyn07XFriction:2
        Dyn08RollingResistance:f Dyn08InducedDragCoeff:f Dyn08PneumaticTrail:f Dyn08PneumaticOffset:f
        Dyn08ZStiffness:3 Dyn08XStiffness:3 Dyn08CStiffness:2 Dyn08ZFriction:2 Dyn08XFriction:2
        Dyn09RollingResistance:f Dyn09InducedDragCoeff:f Dyn09PneumaticTrail:f Dyn09PneumaticOffset:f
        Dyn09ZStiffness:3 Dyn09XStiffness:3 Dyn09CStiffness:2 Dyn09ZFriction:2 Dyn09XFriction:2
        Dyn10RollingResistance:f Dyn10InducedDragCoeff:f Dyn10PneumaticTrail:f Dyn10PneumaticOffset:f
        Dyn10ZStiffness:3 Dyn10XStiffness:3 Dyn10CStiffness:2 Dyn10ZFriction:2 Dyn10XFriction:2
        Dyn11RollingResistance:f Dyn11InducedDragCoeff:f Dyn11PneumaticTrail:f Dyn11PneumaticOffset:f
        Dyn11ZStiffness:3 Dyn11XStiffness:3 Dyn11CStiffness:2 Dyn11ZFriction:2 Dyn11XFriction:2
        Dyn12RollingResistance:f Dyn12InducedDragCoeff:f Dyn12PneumaticTrail:f Dyn12PneumaticOffset:f
        Dyn12ZStiffness:3 Dyn12XStiffness:3 Dyn12CStiffness:2 Dyn12ZFriction:2 Dyn12XFriction:2
        Dyn13RollingResistance:f Dyn13InducedDragCoeff:f Dyn13PneumaticTrail:f Dyn13PneumaticOffset:f
        Dyn13ZStiffness:3 Dyn13XStiffness:3 Dyn13CStiffness:2 Dyn13ZFriction:2 Dyn13XFriction:2
        Dyn14RollingResistance:f Dyn14InducedDragCoeff:f Dyn14PneumaticTrail:f Dyn14PneumaticOffset:f
        Dyn14ZStiffness:3 Dyn14XStiffness:3 Dyn14CStiffness:2 Dyn14ZFriction:2 Dyn14XFriction:2
        Dyn15RollingResistance:f Dyn15InducedDragCoeff:f Dyn15PneumaticTrail:f Dyn15PneumaticOffset:f
        Dyn15ZStiffness:3 Dyn15XStiffness:3 Dyn15CStiffness:2 Dyn15ZFriction:2 Dyn15XFriction:2
        Dyn16RollingResistance:f Dyn16InducedDragCoeff:f Dyn16PneumaticTrail:f Dyn16PneumaticOffset:f
        Dyn16ZStiffness:3 Dyn16XStiffness:3 Dyn16CStiffness:2 Dyn16ZFriction:2 Dyn16XFriction:2
        Dyn17RollingResistance:f Dyn17InducedDragCoeff:f Dyn17PneumaticTrail:f Dyn17PneumaticOffset:f
        Dyn17ZStiffness:3 Dyn17XStiffness:3 Dyn17CStiffness:2 Dyn17ZFriction:2 Dyn17XFriction:2
        Dyn18RollingResistance:f Dyn18InducedDragCoeff:f Dyn18PneumaticTrail:f Dyn18PneumaticOffset:f
        Dyn18ZStiffness:3 Dyn18XStiffness:3 Dyn18CStiffness:2 Dyn18ZFriction:2 Dyn18XFriction:2
        Dyn19RollingResistance:f Dyn19InducedDragCoeff:f Dyn19PneumaticTrail:f Dyn19PneumaticOffset:f
        Dyn19ZStiffness:3 Dyn19XStiffness:3 Dyn19CStiffness:2 Dyn19ZFriction:2 Dyn19XFriction:2
        Dyn20RollingResistance:f Dyn20InducedDragCoeff:f Dyn20PneumaticTrail:f Dyn20PneumaticOffset:f
        Dyn20ZStiffness:3 Dyn20XStiffness:3 Dyn20CStiffness:2 Dyn20ZFriction:2 Dyn20XFriction:2
        Dyn21RollingResistance:f Dyn21InducedDragCoeff:f Dyn21PneumaticTrail:f Dyn21PneumaticOffset:f
        Dyn21ZStiffness:3 Dyn21XStiffness:3 Dyn21CStiffness:2 Dyn21ZFriction:2 Dyn21XFriction:2
        Dyn22RollingResistance:f Dyn22InducedDragCoeff:f Dyn22PneumaticTrail:f Dyn22PneumaticOffset:f
        Dyn22ZStiffness:3 Dyn22XStiffness:3 Dyn22CStiffness:2 Dyn22ZFriction:2 Dyn22XFriction:2
        Dyn23RollingResistance:f Dyn23InducedDragCoeff:f Dyn23PneumaticTrail:f Dyn23PneumaticOffset:f
        Dyn23ZStiffness:3 Dyn23XStiffness:3 Dyn23CStiffness:2 Dyn23ZFriction:2 Dyn23XFriction:2
        Dyn24RollingResistance:f Dyn24InducedDragCoeff:f Dyn24PneumaticTrail:f Dyn24PneumaticOffset:f
        Dyn24ZStiffness:3 Dyn24XStiffness:3 Dyn24CStiffness:2 Dyn24ZFriction:2 Dyn24XFriction:2
        Dyn25RollingResistance:f Dyn25InducedDragCoeff:f Dyn25PneumaticTrail:f Dyn25PneumaticOffset:f
        Dyn25ZStiffness:3 Dyn25XStiffness:3 Dyn25CStiffness:2 Dyn25ZFriction:2 Dyn25XFriction:2
        Dyn26RollingResistance:f Dyn26InducedDragCoeff:f Dyn26PneumaticTrail:f Dyn26PneumaticOffset:f
        Dyn26ZStiffness:3 Dyn26XStiffness:3 Dyn26CStiffness:2 Dyn26ZFriction:2 Dyn26XFriction:2
        Dyn27RollingResistance:f Dyn27InducedDragCoeff:f Dyn27PneumaticTrail:f Dyn27PneumaticOffset:f
        Dyn27ZStiffness:3 Dyn27XStiffness:3 Dyn27CStiffness:2 Dyn27ZFriction:2 Dyn27XFriction:2
        Dyn28RollingResistance:f Dyn28InducedDragCoeff:f Dyn28PneumaticTrail:f Dyn28PneumaticOffset:f
        Dyn28ZStiffness:3 Dyn28XStiffness:3 Dyn28CStiffness:2 Dyn28ZFriction:2 Dyn28XFriction:2
        Dyn29RollingResistance:f Dyn29InducedDragCoeff:f Dyn29PneumaticTrail:f Dyn29PneumaticOffset:f
        Dyn29ZStiffness:3 Dyn29XStiffness:3 Dyn29CStiffness:2 Dyn29ZFriction:2 Dyn29XFriction:2
    """,
    "carsounds": """
        EngineThrottleRpm:f EngineSoundIdle:s EngineSound1:s EngineSound2:s EngineSound3:s EngineSound1Range:3
        EngineSound2Range:3 EngineSound3Range:3 EngineSoundFadeRange:f EngineSoundVolume:f EngineSoundVolumeAcc:f
        EngineLoc:3 EngineAttenuation:2 ExhaustSoundIdle:s ExhaustSound1:s ExhaustSound2:s ExhaustSound3:s
        ExhaustSound1Range:3 ExhaustSound2Range:3 ExhaustSound3Range:3 ExhaustSoundFadeRange:f ExhaustSoundVolume:f
        ExhaustSoundVolumeAcc:f ExhaustLoc:3 ExhaustAttenuation:2
    """,
    "engine": """
        InertiaEngine:f InertiaDriveShaft:f EngineFriction:f DifferentialBias:f DifferentialLock:f
        ClutchReleaseTime:f GearShiftTime:f ClutchEngageTime:f NumGears:i GearRRatio:3 GearRInertia:f Gear1Ratio:3
        Gear1Inertia:f Gear2Ratio:3 Gear2Inertia:f Gear3Ratio:3 Gear3Inertia:f Gear4Ratio:3 Gear4Inertia:f
        Gear5Ratio:3 Gear5Inertia:f Gear6Ratio:3 Gear6Inertia:f EndRatio:f Gear1ShiftUp:f Gear2ShiftUp:f
        Gear3ShiftUp:f Gear4ShiftUp:f Gear5ShiftUp:f Gear2ShiftDown:f Gear3ShiftDown:f Gear4ShiftDown:f
        Gear5ShiftDown:f Gear6ShiftDown:f IdleRpm:f TorqueMax:f TorqueCurveParams:i Torque00:2 Torque01:2 Torque02:2
        Torque03:2 Torque04:2 Torque05:2 Torque06:2 Torque07:2 Torque08:2 Torque09:2 Torque10:2 Torque11:2
        Torque12:2 Torque13:2 Torque14:2 Torque15:2 Torque16:2 Torque17:2 Torque18:2 Torque19:2 ExhaustPeakRpm:f
    """,
    "cpu": """
        Name:s Nationality:i CarModelNovice:i CarModelFTCNovice:i CarModelIntermediate:i CarModelFTCIntermediate:i
        CarModelExpert:i CarModelFTCExpert:i Track1Errors:f Track2Errors:f Track3Errors:f Track4Errors:f
        Track5Errors:f Track1Fatals:f Track2Fatals:f Track3Fatals:f Track4Fatals:f Track5Fatals:f Track1Rate1:f
        Track1Rate2:f Track1Rate3:f Track1Rate4:f Track1Rate5:f Track1Rate6:f Track1Rate7:f Track1Rate8:f
        Track2Rate1:f Track2Rate2:f Track2Rate3:f Track2Rate4:f Track2Rate5:f Track2Rate6:f Track2Rate7:f
        Track2Rate8:f Track3Rate1:f Track3Rate2:f Track3Rate3:f Track3Rate4:f Track3Rate5:f Track3Rate6:f
        Track3Rate7:f Track3Rate8:f Track4Rate1:f Track4Rate2:f Track4Rate3:f Track4Rate4:f Track4Rate5:f
        Track4Rate6:f Track4Rate7:f Track4Rate8:f Track5Rate1:f Track5Rate2:f Track5Rate3:f Track5Rate4:f
        Track5Rate5:f Track5Rate6:f Track5Rate7:f Track5Rate8:f
    """,
    "video": """
        VideoOutFps:i
    """,
    "input": """
        BufferSize:i ForceDigitalSteering:i AxisMinValue:i AxisMaxValue:i OverrideRanges:i AnalogXAxisRange:2
        AnalogYAxisRange:2 AnalogZAxisRange:2 AnalogRXAxisRange:2 AnalogRYAxisRange:2 AnalogRZAxisRange:2
        SteeringExponent:f ThrottleExponent:f BrakeExponent:f
    """,
    "ai": """
        DriverName:s DriverNationality:i BrakingStart:f BrakingEnd:f BrakingHardness:f OversteeringStrength:f
        SlowDownStart:f SlowDownHardness:f
    """,
}


def keys(table):
    """{name: type} of one table."""
    return dict(item.rsplit(":", 1) for item in TABLES[table].split())
