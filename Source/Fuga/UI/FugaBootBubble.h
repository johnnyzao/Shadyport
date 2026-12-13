#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Rendering/Texture2DResource.h"
#include "RHI.h"

// 1-to-1 pixel-accurate C++ renderer for the approved FUGA Lacre + Realistic Glass Water Bubble pre-loader.
// Matches boot-lacre-mare.js (Sal & Cobalto) without Slate geometric approximations.
namespace FugaBootBubble
{
    constexpr int32 BubbleSize = 360;
    constexpr int32 SealSize = 170;

    inline float Clamp01(float V) { return FMath::Clamp(V, 0.f, 1.f); }
    inline float SmoothStep(float A, float B, float X)
    {
        const float T = Clamp01((X - A) / FMath::Max(1e-5f, B - A));
        return T * T * (3.f - 2.f * T);
    }

    struct FRGBA
    {
        float R = 0, G = 0, B = 0, A = 0;
        // Blend Src (straight alpha) over Dst (premultiplied or straight)
        void BlendOver(float SR, float SG, float SB, float SA)
        {
            if (SA <= 0.0005f) return;
            const float Inv = 1.f - SA;
            const float OutA = SA + A * Inv;
            if (OutA > 1e-5f)
            {
                R = (SR * SA + R * A * Inv) / OutA;
                G = (SG * SA + G * A * Inv) / OutA;
                B = (SB * SA + B * A * Inv) / OutA;
                A = OutA;
            }
        }
    };

    inline uint8 ToByte(float V) { return uint8(FMath::Clamp(FMath::RoundToInt(V * 255.f), 0, 255)); }

    inline void UploadTexture(UTexture2D* Tex, int32 W, int32 H, TArray<uint8>&& Bytes)
    {
        if (!Tex || !Tex->GetResource() || Bytes.Num() != W * H * 4) return;
        uint8* HeapData = new uint8[Bytes.Num()];
        FMemory::Memcpy(HeapData, Bytes.GetData(), Bytes.Num());
        auto* Region = new FUpdateTextureRegion2D(0, 0, 0, 0, W, H);
        Tex->UpdateTextureRegions(0, 1, Region, uint32(W * 4), 4u, HeapData,
            [](uint8* SrcData, const FUpdateTextureRegion2D* Regions)
            {
                delete[] SrcData;
                delete Regions;
            });
    }

    inline UTexture2D* CreateDynamicRGBA(int32 W, int32 H)
    {
        UTexture2D* Tex = UTexture2D::CreateTransient(W, H, PF_B8G8R8A8);
        if (!Tex) return nullptr;
        Tex->SRGB = true;
        Tex->Filter = TF_Bilinear;
        Tex->AddressX = TA_Clamp;
        Tex->AddressY = TA_Clamp;
        Tex->LODGroup = TEXTUREGROUP_UI;
        Tex->UpdateResource();
        return Tex;
    }

    // Distance from point (PX, PY) to line segment (AX, AY)-(BX, BY)
    inline float DistToSegment(float PX, float PY, float AX, float AY, float BX, float BY)
    {
        const float VX = BX - AX, VY = BY - AY;
        const float WX = PX - AX, WY = PY - AY;
        const float Len2 = VX * VX + VY * VY;
        const float T = Len2 > 1e-6f ? Clamp01((WX * VX + WY * VY) / Len2) : 0.f;
        const float DX = PX - (AX + T * VX), DY = PY - (AY + T * VY);
        return FMath::Sqrt(DX * DX + DY * DY);
    }

    // Bake static 256x144 radial Cobalto Noite vignette for the slow filmic backdrop fade-in
    inline UTexture2D* BuildVignetteTexture()
    {
        constexpr int32 W = 256, H = 144;
        UTexture2D* Tex = CreateDynamicRGBA(W, H);
        if (!Tex) return nullptr;
        TArray<uint8> Data;
        Data.SetNumUninitialized(W * H * 4);
        const float CX = W * 0.5f, CY = H * 0.46f, MaxR = W * 0.62f;
        for (int32 Y = 0; Y < H; ++Y)
        {
            for (int32 X = 0; X < W; ++X)
            {
                const float D = FMath::Sqrt((X - CX) * (X - CX) + (Y - CY) * (Y - CY));
                const float U = Clamp01(D / MaxR);
                float R, G, B;
                if (U < 0.55f)
                {
                    const float K = U / 0.55f;
                    R = FMath::Lerp(18.f / 255.f, 12.f / 255.f, K);
                    G = FMath::Lerp(34.f / 255.f, 23.f / 255.f, K);
                    B = FMath::Lerp(56.f / 255.f, 38.f / 255.f, K);
                }
                else
                {
                    const float K = (U - 0.55f) / 0.45f;
                    R = FMath::Lerp(12.f / 255.f, 6.f / 255.f, K);
                    G = FMath::Lerp(23.f / 255.f, 13.f / 255.f, K);
                    B = FMath::Lerp(38.f / 255.f, 24.f / 255.f, K);
                }
                const int32 Idx = (Y * W + X) * 4;
                Data[Idx + 0] = ToByte(B);
                Data[Idx + 1] = ToByte(G);
                Data[Idx + 2] = ToByte(R);
                Data[Idx + 3] = 255;
            }
        }
        UploadTexture(Tex, W, H, MoveTemp(Data));
        return Tex;
    }

    // Bake pointed hexagonal Lacre half (170x170), matching the exact SVG polygon from boot-lacre-mare.js
    inline UTexture2D* BuildSealTexture(bool bRight)
    {
        UTexture2D* Tex = CreateDynamicRGBA(SealSize, SealSize);
        if (!Tex) return nullptr;
        TArray<uint8> Data;
        Data.SetNumUninitialized(SealSize * SealSize * 4);

        // Left polygon: (170,14)-(68,14)-(18,85)-(68,156)-(170,156)
        // Right polygon is mirrored across X = 85
        auto TestPoly = [](float X, float Y, float XFlat, float XCorner, float XTip, float YTop, float YBot, float& OutEdgeDist) -> bool
        {
            const float YMid = (YTop + YBot) * 0.5f;
            const float HalfH = (YBot - YTop) * 0.5f;
            const float NormY = FMath::Abs(Y - YMid) / FMath::Max(1.f, HalfH);
            const float LeftBound = FMath::Lerp(XTip, XCorner, NormY);
            const bool bIn = (Y >= YTop && Y <= YBot && X >= LeftBound && X <= XFlat);
            float D = DistToSegment(X, Y, XFlat, YTop, XCorner, YTop);
            D = FMath::Min(D, DistToSegment(X, Y, XCorner, YTop, XTip, YMid));
            D = FMath::Min(D, DistToSegment(X, Y, XTip, YMid, XCorner, YBot));
            D = FMath::Min(D, DistToSegment(X, Y, XCorner, YBot, XFlat, YBot));
            D = FMath::Min(D, DistToSegment(X, Y, XFlat, YBot, XFlat, YTop));
            OutEdgeDist = D;
            return bIn;
        };

        for (int32 PY = 0; PY < SealSize; ++PY)
        {
            for (int32 PX = 0; PX < SealSize; ++PX)
            {
                const float X = bRight ? float(SealSize - 1 - PX) : float(PX);
                const float Y = float(PY);
                FRGBA Pix;

                float OuterD = 0.f;
                const bool bInOuter = TestPoly(X, Y, 169.f, 68.f, 18.f, 14.f, 156.f, OuterD);
                const float SignedOuter = bInOuter ? -OuterD : OuterD;
                const float FillA = Clamp01(0.5f - SignedOuter);
                if (FillA > 0.f)
                {
                    // Cobalto Noite #0c1726 fill
                    Pix.BlendOver(12.f / 255.f, 23.f / 255.f, 38.f / 255.f, FillA);
                }

                // Inner subtle cyan bevel line
                float InnerD = 0.f;
                TestPoly(X, Y, 164.f, 77.f, 37.f, 29.f, 141.f, InnerD);
                const float InnerStrokeA = Clamp01(0.95f - InnerD) * 0.34f;
                if (InnerStrokeA > 0.f)
                {
                    Pix.BlendOver(74.f / 255.f, 216.f / 255.f, 232.f / 255.f, InnerStrokeA);
                }

                // Outer Ciano Sinal #4ad8e8 border (2.5px)
                const float OuterStrokeA = Clamp01(1.65f - OuterD);
                if (OuterStrokeA > 0.f)
                {
                    Pix.BlendOver(74.f / 255.f, 216.f / 255.f, 232.f / 255.f, OuterStrokeA);
                }

                // Vertical Laranja Alerta #ff6b3d fracture seam on the center edge
                if (Y >= 13.f && Y <= 157.f)
                {
                    const float SeamD = FMath::Abs(X - 168.5f);
                    const float SeamA = Clamp01(1.85f - SeamD);
                    if (SeamA > 0.f)
                    {
                        Pix.BlendOver(255.f / 255.f, 107.f / 255.f, 61.f / 255.f, SeamA);
                    }
                }

                const int32 Idx = (PY * SealSize + PX) * 4;
                Data[Idx + 0] = ToByte(Pix.B);
                Data[Idx + 1] = ToByte(Pix.G);
                Data[Idx + 2] = ToByte(Pix.R);
                Data[Idx + 3] = ToByte(Pix.A);
            }
        }
        UploadTexture(Tex, SealSize, SealSize, MoveTemp(Data));
        return Tex;
    }

    struct FMicroBubble
    {
        float X, Y, R, Speed, Wobble, Alpha;
    };

    inline const TArray<FMicroBubble>& GetBubbles()
    {
        static TArray<FMicroBubble> List = []()
        {
            TArray<FMicroBubble> Out;
            uint32 S = 1143u;
            auto Rng = [&S]() -> float
            {
                S = S * 1664525u + 1013904223u;
                return float(S) / 4294967296.f;
            };
            Out.Reserve(26);
            for (int32 I = 0; I < 26; ++I)
            {
                Out.Add({
                    (Rng() - 0.5f) * 2.f,
                    Rng(),
                    1.0f + Rng() * 2.2f,
                    0.14f + Rng() * 0.24f,
                    Rng() * UE_TWO_PI,
                    0.20f + Rng() * 0.42f
                });
            }
            return Out;
        }();
        return List;
    }

    inline float WaveY(float X, float BaseY, float Amp, float T, float Phase, float Freq)
    {
        return BaseY
            + FMath::Sin(X * Freq + T * 2.15f + Phase) * Amp
            + FMath::Sin(X * (Freq * 1.85f) - T * 3.1f + Phase * 1.4f) * (Amp * 0.42f)
            + FMath::Cos(X * (Freq * 0.65f) + T * 1.35f) * (Amp * 0.28f);
    }

    // Render 1-to-1 glass water bubble frame into BubbleTex
    inline void RenderBubble(UTexture2D* BubbleTex, float BootP, float BootT, bool bReduced)
    {
        if (!BubbleTex) return;
        TArray<uint8> Data;
        Data.SetNumZeroed(BubbleSize * BubbleSize * 4);

        const float Appear = bReduced ? 1.f : SmoothStep(0.10f, 0.28f, BootP);
        if (Appear <= 0.005f)
        {
            UploadTexture(BubbleTex, BubbleSize, BubbleSize, MoveTemp(Data));
            return;
        }

        const float Spring = Appear < 1.f ? Appear + FMath::Sin(Appear * UE_PI) * 0.04f : 1.f;
        const float R = FMath::Max(2.f, 114.f * Spring);
        const float WaterP = SmoothStep(0.16f, 0.98f, BootP);
        const float MasterA = FMath::Min(1.f, Appear * 1.2f);
        const float BaseY = FMath::Lerp(R + 12.f, -R - 12.f, WaterP);
        const float EdgeDamp = FMath::Sin(Clamp01(WaterP) * UE_PI);
        const float Amp = bReduced ? 1.4f : (3.0f + EdgeDamp * 6.0f);
        const float WT = bReduced ? 0.f : BootT;
        const float CX = BubbleSize * 0.5f, CY = BubbleSize * 0.5f;

        // Precompute wave curves for every X column (super fast!)
        float BackY[BubbleSize], FrontY[BubbleSize];
        for (int32 PX = 0; PX < BubbleSize; ++PX)
        {
            const float LX = float(PX) - CX;
            const float EdgeRatio = FMath::Min(1.f, FMath::Abs(LX) / R);
            const float Meniscus = -FMath::Pow(EdgeRatio, 4.f) * 5.0f;
            BackY[PX] = WaveY(LX, BaseY - 3.2f, Amp * 0.78f, -WT * 0.85f, 2.1f, 0.023f);
            FrontY[PX] = WaveY(LX, BaseY, Amp, WT, 0.f, 0.028f) + Meniscus;
        }

        // Precompute caustic centers
        float CausticX[4], CausticY[4];
        for (int32 I = 0; I < 4; ++I)
        {
            CausticX[I] = FMath::Sin(WT * 0.9f + I * 1.9f) * (R * 0.45f);
            CausticY[I] = BaseY + 16.f + I * 22.f;
        }

        // Precompute rising micro-bubbles
        const auto& Bubbles = GetBubbles();
        struct FActiveBubble { float X, Y, R, A; };
        TArray<FActiveBubble> ActiveBubbles;
        if (!bReduced && WaterP > 0.05f)
        {
            ActiveBubbles.Reserve(Bubbles.Num());
            for (const auto& B : Bubbles)
            {
                const float BYFrac = FMath::Frac(B.Y - WT * B.Speed + 10.f);
                const float BY = FMath::Lerp(BaseY + 7.f, R - 4.f, BYFrac);
                if (BY <= BaseY + 5.f || BY > R) continue;
                const float BX = B.X * (R * 0.82f) + FMath::Sin(WT * 2.2f + B.Wobble) * 3.8f;
                if (BX * BX + BY * BY < (R - 4.f) * (R - 4.f))
                {
                    ActiveBubbles.Add({ BX, BY, B.R, B.Alpha });
                }
            }
        }

        const float ProgressAngle = -UE_HALF_PI + UE_TWO_PI * WaterP;
        const float RingR = R + 5.f;
        const float GlintR = R - 10.f;
        const float PinX = -R * 0.46f, PinY = -R * 0.56f;

        for (int32 PY = 0; PY < BubbleSize; ++PY)
        {
            const float LY = float(PY) - CY;
            for (int32 PX = 0; PX < BubbleSize; ++PX)
            {
                const float LX = float(PX) - CX;
                const float Dist = FMath::Sqrt(LX * LX + LY * LY);
                if (Dist > R * 1.46f + 8.f) continue;

                FRGBA Pix;

                // 1. Soft ocean ambient halo behind bubble
                const float HaloDist = FMath::Sqrt(LX * LX + (LY - 7.f) * (LY - 7.f));
                if (HaloDist < R * 1.45f)
                {
                    const float U = Clamp01((HaloDist - R * 0.5f) / FMath::Max(1.f, R * 0.95f));
                    const float HA = (1.f - U) * (1.f - U) * 0.30f;
                    Pix.BlendOver(20.f / 255.f, 74.f / 255.f, 98.f / 255.f, HA);
                }

                // 2. Interior of the circular glass bubble (anti-aliased)
                const float InsideA = Clamp01(R - Dist + 0.5f);
                if (InsideA > 0.f)
                {
                    FRGBA Cav;
                    // Radial glass cavity (#142c3c -> #0b1b28 -> #07121b)
                    const float CD = FMath::Sqrt((LX + R * 0.25f) * (LX + R * 0.25f) + (LY + R * 0.3f) * (LY + R * 0.3f));
                    const float CU = Clamp01(CD / (R * 1.15f));
                    if (CU < 0.65f)
                    {
                        const float K = CU / 0.65f;
                        Cav = { FMath::Lerp(20.f / 255.f, 11.f / 255.f, K), FMath::Lerp(44.f / 255.f, 27.f / 255.f, K), FMath::Lerp(60.f / 255.f, 40.f / 255.f, K), 1.f };
                    }
                    else
                    {
                        const float K = (CU - 0.65f) / 0.35f;
                        Cav = { FMath::Lerp(11.f / 255.f, 7.f / 255.f, K), FMath::Lerp(27.f / 255.f, 18.f / 255.f, K), FMath::Lerp(40.f / 255.f, 27.f / 255.f, K), 1.f };
                    }

                    // Water layers
                    if (WaterP > 0.001f)
                    {
                        // Layer A: Back swell wave
                        const float BackA = Clamp01(LY - BackY[PX] + 0.5f) * 0.56f;
                        if (BackA > 0.f) Cav.BlendOver(20.f / 255.f, 74.f / 255.f, 96.f / 255.f, BackA);

                        // Layer B: Front 4-stop Atlantic water body
                        const float FY = FrontY[PX];
                        const float FrontA = Clamp01(LY - FY + 0.5f);
                        if (FrontA > 0.f)
                        {
                            const float WU = Clamp01((LY - (BaseY - 12.f)) / FMath::Max(1.f, (R + 10.f) - (BaseY - 12.f)));
                            float WR, WG, WB, WA;
                            if (WU < 0.16f)
                            {
                                const float K = WU / 0.16f;
                                WR = FMath::Lerp(84.f, 38.f, K) / 255.f; WG = FMath::Lerp(174.f, 122.f, K) / 255.f; WB = FMath::Lerp(192.f, 146.f, K) / 255.f; WA = FMath::Lerp(0.88f, 0.90f, K);
                            }
                            else if (WU < 0.55f)
                            {
                                const float K = (WU - 0.16f) / 0.39f;
                                WR = FMath::Lerp(38.f, 18.f, K) / 255.f; WG = FMath::Lerp(122.f, 72.f, K) / 255.f; WB = FMath::Lerp(146.f, 96.f, K) / 255.f; WA = FMath::Lerp(0.90f, 0.95f, K);
                            }
                            else
                            {
                                const float K = (WU - 0.55f) / 0.45f;
                                WR = FMath::Lerp(18.f, 8.f, K) / 255.f; WG = FMath::Lerp(72.f, 34.f, K) / 255.f; WB = FMath::Lerp(96.f, 52.f, K) / 255.f; WA = FMath::Lerp(0.95f, 0.98f, K);
                            }
                            Cav.BlendOver(WR, WG, WB, WA * FrontA);

                            // Layer C: Soft underwater caustics shimmer
                            if (!bReduced)
                            {
                                for (int32 C = 0; C < 4; ++C)
                                {
                                    const float DX = LX - CausticX[C], DY = LY - CausticY[C];
                                    const float CD2 = DX * DX + DY * DY;
                                    if (CD2 < 3844.f) // 62^2
                                    {
                                        const float K = 1.f - FMath::Sqrt(CD2) / 62.f;
                                        Cav.BlendOver(186.f / 255.f, 238.f / 255.f, 246.f / 255.f, K * K * 0.13f * FrontA);
                                    }
                                }
                            }
                        }

                        // Layer D: Rising underwater micro-bubbles
                        for (const auto& B : ActiveBubbles)
                        {
                            const float DX = LX - B.X, DY = LY - B.Y;
                            const float BD = FMath::Sqrt(DX * DX + DY * DY);
                            if (BD < B.R + 1.f)
                            {
                                const float BF = Clamp01(B.R - BD + 0.5f) * B.A * 0.55f;
                                const float BS = Clamp01(0.8f - FMath::Abs(BD - B.R)) * B.A * 0.7f;
                                if (BF > 0.f) Cav.BlendOver(235.f / 255.f, 250.f / 255.f, 1.f, BF);
                                if (BS > 0.f) Cav.BlendOver(1.f, 1.f, 1.f, BS);
                            }
                        }

                        // Layer E: Subsurface refraction line + crisp sunlit Branco Sal / Ciano Sinal meniscus crest
                        const float SubDist = FMath::Abs(LY - (FY + 3.8f));
                        if (SubDist < 2.2f)
                        {
                            Cav.BlendOver(170.f / 255.f, 232.f / 255.f, 242.f / 255.f, (1.f - SubDist / 2.2f) * 0.34f);
                        }
                        const float CrestDist = FMath::Abs(LY - FY);
                        if (CrestDist < 1.8f)
                        {
                            const float XFrac = Clamp01((LX + R) / (R * 2.f));
                            const float CrestA = (1.f - CrestDist / 1.8f) * (0.28f + 0.67f * FMath::Sin(XFrac * UE_PI));
                            const float CyanMix = SmoothStep(0.35f, 0.62f, XFrac);
                            Cav.BlendOver(
                                FMath::Lerp(1.f, 74.f / 255.f, CyanMix),
                                FMath::Lerp(1.f, 216.f / 255.f, CyanMix),
                                FMath::Lerp(1.f, 232.f / 255.f, CyanMix),
                                CrestA);
                        }
                    }

                    // Glass inner edge vignette
                    if (Dist > R * 0.72f)
                    {
                        const float EU = Clamp01((Dist - R * 0.72f) / FMath::Max(1.f, R * 0.28f));
                        if (EU < 0.65f) Cav.BlendOver(8.f / 255.f, 20.f / 255.f, 32.f / 255.f, (EU / 0.65f) * 0.26f);
                        else Cav.BlendOver(1.f, 1.f, 1.f, ((EU - 0.65f) / 0.35f) * 0.22f);
                    }

                    // Upper-left curved specular glass highlight arc + pinpoint reflection
                    if (R > 16.f)
                    {
                        const float Ang = FMath::Atan2(LY, LX);
                        if (Ang >= -UE_PI * 0.84f && Ang <= -UE_PI * 0.40f)
                        {
                            const float ArcD = FMath::Abs(Dist - GlintR);
                            const float EndFade = SmoothStep(-UE_PI * 0.84f, -UE_PI * 0.79f, Ang)
                                * (1.f - SmoothStep(-UE_PI * 0.45f, -UE_PI * 0.40f, Ang));
                            if (ArcD < 2.6f)
                            {
                                Cav.BlendOver(1.f, 1.f, 1.f, (1.f - ArcD / 2.6f) * 0.34f * EndFade);
                            }
                        }
                        const float PinD = FMath::Sqrt((LX - PinX) * (LX - PinX) + (LY - PinY) * (LY - PinY));
                        if (PinD < 4.8f)
                        {
                            Cav.BlendOver(1.f, 1.f, 1.f, Clamp01(4.2f - PinD) * 0.42f);
                        }
                    }

                    Pix.BlendOver(Cav.R, Cav.G, Cav.B, InsideA);
                }

                // 3. Subtle glass outer rim
                const float RimD = FMath::Abs(Dist - (R + 0.8f));
                if (RimD < 1.3f)
                {
                    Pix.BlendOver(1.f, 1.f, 1.f, (1.f - RimD / 1.3f) * 0.24f);
                }

                // 4. Anti-aliased Ciano Sinal perimeter progress ring with soft glow
                if (WaterP > 0.002f)
                {
                    const float RingD = FMath::Abs(Dist - RingR);
                    if (RingD < 7.5f)
                    {
                        float Ang = FMath::Atan2(LY, LX);
                        if (Ang < -UE_HALF_PI) Ang += UE_TWO_PI;
                        const bool bOnArc = (Ang <= ProgressAngle);
                        if (bOnArc)
                        {
                            if (RingD < 1.8f) Pix.BlendOver(74.f / 255.f, 216.f / 255.f, 232.f / 255.f, Clamp01(1.45f - RingD));
                            else Pix.BlendOver(74.f / 255.f, 216.f / 255.f, 232.f / 255.f, FMath::Pow(1.f - RingD / 7.5f, 2.2f) * 0.36f);
                        }
                    }
                }

                const int32 Idx = (PY * BubbleSize + PX) * 4;
                Data[Idx + 0] = ToByte(Pix.B);
                Data[Idx + 1] = ToByte(Pix.G);
                Data[Idx + 2] = ToByte(Pix.R);
                Data[Idx + 3] = ToByte(Pix.A * MasterA);
            }
        }

        UploadTexture(BubbleTex, BubbleSize, BubbleSize, MoveTemp(Data));
    }
}
