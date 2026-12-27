#pragma once
#include <framegen/nvngx/IFGNvngx.h>
#include <proxies/Nvngx_Proxy.h>

class Nvngx_DllProxy : public IFGNvngx
{
  private:
    ID3D12Resource* depthCopy[2] {};

  protected:
    NgxFeatureModule ngx;

    // ILION: the dll takes Init_Ext as NVIDIA's runtime (nvngx.dll) does, with the NVSDK_NGX_FeatureCommonInfo, not as
    // a feature dll does, with NVSDK_NGX_Parameter
    bool runtimeInitExt = false;

    // What PopulateParameters reports before init
    int reportedMaxFakeFrames = 0;
    int reportedAvailable = 1;
    feature_version antighostingVersion {};
    int reportedInterpolationTime = 0;
    int reportedCaptureList = 0;

    virtual void LoadLibraries() = 0;

    // ILION 1.5: the D3D12 entry points of ILION's DLSSG replacements (XeMFG XMX, DLSSG-XeFG, ANR FG, HelixSR), one place
    // for the four. D3D12 only on purpose: they are DX12 replacements, ngx.LoadExports() would also load their Vulkan
    // entry points and offer them to Vulkan games untested. Each caller checks which ones it requires
    void LoadDx12Exports()
    {
        const auto get = [this](const char* name) { return (void*) GetProcAddress(ngx.dll, name); };
        ngx.D3D12_Init = (PFN_D3D12_Init) get("NVSDK_NGX_D3D12_Init");
        ngx.D3D12_Init_Ext = (PFN_Feature_D3D12_Init_Ext) get("NVSDK_NGX_D3D12_Init_Ext");
        ngx.D3D12_Shutdown = (PFN_D3D12_Shutdown) get("NVSDK_NGX_D3D12_Shutdown");
        ngx.D3D12_Shutdown1 = (PFN_D3D12_Shutdown1) get("NVSDK_NGX_D3D12_Shutdown1");
        ngx.D3D12_GetScratchBufferSize = (PFN_D3D12_GetScratchBufferSize) get("NVSDK_NGX_D3D12_GetScratchBufferSize");
        ngx.D3D12_CreateFeature = (PFN_D3D12_CreateFeature) get("NVSDK_NGX_D3D12_CreateFeature");
        ngx.D3D12_ReleaseFeature = (PFN_D3D12_ReleaseFeature) get("NVSDK_NGX_D3D12_ReleaseFeature");
        ngx.D3D12_GetFeatureRequirements =
            (PFN_D3D12_GetFeatureRequirements) get("NVSDK_NGX_D3D12_GetFeatureRequirements");
        ngx.D3D12_EvaluateFeature = (PFN_D3D12_EvaluateFeature) get("NVSDK_NGX_D3D12_EvaluateFeature");
        ngx.D3D12_PopulateParameters_Impl =
            (PFN_D3D12_PopulateParameters_Impl) get("NVSDK_NGX_D3D12_PopulateParameters_Impl");
    }

    // ILION 1.5.6 Beta 8: the Vulkan entry points, for a replacement that is also offered to Vulkan games (DLSSG-XeFG).
    // All or none: false leaves Vulkan off and D3D12 as it was
    bool LoadVulkanExports()
    {
        const auto get = [this](const char* name) { return (void*) GetProcAddress(ngx.dll, name); };
        ngx.VULKAN_Init = (decltype(ngx.VULKAN_Init)) get("NVSDK_NGX_VULKAN_Init");
        ngx.VULKAN_Init_Ext = (decltype(ngx.VULKAN_Init_Ext)) get("NVSDK_NGX_VULKAN_Init_Ext");
        ngx.VULKAN_Init_Ext2 = (decltype(ngx.VULKAN_Init_Ext2)) get("NVSDK_NGX_VULKAN_Init_Ext2");
        ngx.VULKAN_Shutdown = (decltype(ngx.VULKAN_Shutdown)) get("NVSDK_NGX_VULKAN_Shutdown");
        ngx.VULKAN_Shutdown1 = (decltype(ngx.VULKAN_Shutdown1)) get("NVSDK_NGX_VULKAN_Shutdown1");
        ngx.VULKAN_GetScratchBufferSize =
            (decltype(ngx.VULKAN_GetScratchBufferSize)) get("NVSDK_NGX_VULKAN_GetScratchBufferSize");
        ngx.VULKAN_CreateFeature = (decltype(ngx.VULKAN_CreateFeature)) get("NVSDK_NGX_VULKAN_CreateFeature");
        ngx.VULKAN_CreateFeature1 = (decltype(ngx.VULKAN_CreateFeature1)) get("NVSDK_NGX_VULKAN_CreateFeature1");
        ngx.VULKAN_ReleaseFeature = (decltype(ngx.VULKAN_ReleaseFeature)) get("NVSDK_NGX_VULKAN_ReleaseFeature");
        ngx.VULKAN_GetFeatureRequirements =
            (decltype(ngx.VULKAN_GetFeatureRequirements)) get("NVSDK_NGX_VULKAN_GetFeatureRequirements");
        ngx.VULKAN_EvaluateFeature = (decltype(ngx.VULKAN_EvaluateFeature)) get("NVSDK_NGX_VULKAN_EvaluateFeature");
        ngx.VULKAN_PopulateParameters_Impl =
            (decltype(ngx.VULKAN_PopulateParameters_Impl)) get("NVSDK_NGX_VULKAN_PopulateParameters_Impl");

        // CreateFeature1 and the Init variants fall back in the calls, the rest are called without asking
        const bool complete = ngx.VULKAN_Init && ngx.VULKAN_Shutdown && ngx.VULKAN_Shutdown1 &&
                              ngx.VULKAN_GetScratchBufferSize && ngx.VULKAN_CreateFeature && ngx.VULKAN_ReleaseFeature &&
                              ngx.VULKAN_GetFeatureRequirements && ngx.VULKAN_EvaluateFeature &&
                              ngx.VULKAN_PopulateParameters_Impl;
        if (!complete)
            ngx.VULKAN_Init = nullptr;
        return complete;
    }

    // Fills reportedMaxFakeFrames, reportedAvailable, antighostingVersion, reportedInterpolationTime and
    // reportedCaptureList from
    // PopulateParameters, D3D12's or else Vulkan's
    void QueryReportedParameters();

    // DLSSG.ShowDebug and DLSSG.DispatchFlags from the config
    static void SetDispatchFlags(NVSDK_NGX_Parameter* InParameters);

  public:
    Nvngx_DllProxy() = default;
    ~Nvngx_DllProxy()
    {
        if (ngx.dll)
            FreeLibrary(ngx.dll);

        SAFE_RELEASE(depthCopy[0]);
        SAFE_RELEASE(depthCopy[1]);
    };

    bool isDx12Available() override final { return ngx.D3D12_Init != nullptr; };
    bool isVulkanAvailable() override final { return ngx.VULKAN_Init != nullptr; };

    // A provider reporting the antighosting (GhostBuster) version is DLSS Enabler's frame generation or passes its
    // parameters through, so it takes DLSS Enabler's DLSSG.DispatchFlags
    feature_version extraVersion() override { return antighostingVersion; }
    bool supportsDispatchFlags() override { return antighostingVersion.major != 0 || antighostingVersion.minor != 0; }
    bool supportsInterpolationTime() override { return reportedInterpolationTime != 0; }
    bool supportsCaptureList() override { return reportedCaptureList != 0; }

    // D3D12
    NVSDK_NGX_Result D3D12_Init(unsigned long long InApplicationId, const wchar_t* InApplicationDataPath,
                                ID3D12Device* InDevice, const NVSDK_NGX_FeatureCommonInfo* InFeatureInfo,
                                NVSDK_NGX_Version InSDKVersion) override;

    NVSDK_NGX_Result D3D12_Init_Ext(unsigned long long InApplicationId, const wchar_t* InApplicationDataPath,
                                    ID3D12Device* InDevice, NVSDK_NGX_Version InSDKVersion,
                                    const NVSDK_NGX_FeatureCommonInfo* InFeatureInfo) override;

    NVSDK_NGX_Result D3D12_Shutdown() override;

    NVSDK_NGX_Result D3D12_Shutdown1(ID3D12Device* InDevice) override;

    NVSDK_NGX_Result D3D12_GetScratchBufferSize(NVSDK_NGX_Feature InFeatureId, const NVSDK_NGX_Parameter* InParameters,
                                                size_t* OutSizeInBytes) override;

    NVSDK_NGX_Result D3D12_CreateFeature(ID3D12GraphicsCommandList* InCmdList, NVSDK_NGX_Feature InFeatureID,
                                         NVSDK_NGX_Parameter* InParameters, NVSDK_NGX_Handle** OutHandle) override;

    NVSDK_NGX_Result D3D12_ReleaseFeature(NVSDK_NGX_Handle* InHandle) override;

    NVSDK_NGX_Result D3D12_GetFeatureRequirements(IDXGIAdapter* Adapter,
                                                  const NVSDK_NGX_FeatureDiscoveryInfo* FeatureDiscoveryInfo,
                                                  NVSDK_NGX_FeatureRequirement* OutSupported) override;

    NVSDK_NGX_Result D3D12_EvaluateFeature(ID3D12GraphicsCommandList* InCmdList,
                                           const NVSDK_NGX_Handle* InFeatureHandle, NVSDK_NGX_Parameter* InParameters,
                                           PFN_NVSDK_NGX_ProgressCallback InCallback) override;

    NVSDK_NGX_Result D3D12_PopulateParameters_Impl(NVSDK_NGX_Parameter* InParameters) override;

    // Vulkan
    NVSDK_NGX_Result VULKAN_Init(unsigned long long InApplicationId, const wchar_t* InApplicationDataPath,
                                 VkInstance InInstance, VkPhysicalDevice InPD, VkDevice InDevice,
                                 PFN_vkGetInstanceProcAddr InGIPA, PFN_vkGetDeviceProcAddr InGDPA,
                                 const NVSDK_NGX_FeatureCommonInfo* InFeatureInfo,
                                 NVSDK_NGX_Version InSDKVersion) override;

    NVSDK_NGX_Result VULKAN_Init_Ext(unsigned long long InApplicationId, const wchar_t* InApplicationDataPath,
                                     VkInstance InInstance, VkPhysicalDevice InPD, VkDevice InDevice,
                                     NVSDK_NGX_Version InSDKVersion,
                                     const NVSDK_NGX_FeatureCommonInfo* InFeatureInfo) override;

    NVSDK_NGX_Result VULKAN_Init_Ext2(unsigned long long InApplicationId, const wchar_t* InApplicationDataPath,
                                      VkInstance InInstance, VkPhysicalDevice InPD, VkDevice InDevice,
                                      PFN_vkGetInstanceProcAddr InGIPA, PFN_vkGetDeviceProcAddr InGDPA,
                                      NVSDK_NGX_Version InSDKVersion,
                                      const NVSDK_NGX_FeatureCommonInfo* InFeatureInfo) override;

    NVSDK_NGX_Result VULKAN_Shutdown() override;

    NVSDK_NGX_Result VULKAN_Shutdown1(VkDevice InDevice) override;

    NVSDK_NGX_Result VULKAN_GetScratchBufferSize(NVSDK_NGX_Feature InFeatureId, const NVSDK_NGX_Parameter* InParameters,
                                                 size_t* OutSizeInBytes) override;

    NVSDK_NGX_Result VULKAN_CreateFeature(VkCommandBuffer InCmdBuffer, NVSDK_NGX_Feature InFeatureID,
                                          NVSDK_NGX_Parameter* InParameters, NVSDK_NGX_Handle** OutHandle) override;

    NVSDK_NGX_Result VULKAN_CreateFeature1(VkDevice InDevice, VkCommandBuffer InCmdList, NVSDK_NGX_Feature InFeatureID,
                                           NVSDK_NGX_Parameter* InParameters, NVSDK_NGX_Handle** OutHandle) override;

    NVSDK_NGX_Result VULKAN_ReleaseFeature(NVSDK_NGX_Handle* InHandle) override;

    NVSDK_NGX_Result VULKAN_GetFeatureRequirements(const VkInstance Instance, const VkPhysicalDevice PhysicalDevice,
                                                   const NVSDK_NGX_FeatureDiscoveryInfo* FeatureDiscoveryInfo,
                                                   NVSDK_NGX_FeatureRequirement* OutSupported) override;

    NVSDK_NGX_Result VULKAN_EvaluateFeature(VkCommandBuffer InCmdList, const NVSDK_NGX_Handle* InFeatureHandle,
                                            NVSDK_NGX_Parameter* InParameters,
                                            PFN_NVSDK_NGX_ProgressCallback InCallback) override;

    NVSDK_NGX_Result VULKAN_PopulateParameters_Impl(NVSDK_NGX_Parameter* InParameters) override;
};
