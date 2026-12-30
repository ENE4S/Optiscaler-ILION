#pragma once

#include <atomic>
#include <d3d12.h>
#include <nvsdk_ngx.h>
#include <wrl/client.h>

#include <shaders/reproject/Reproject_Dx12.h>

// ILION 1.5.6: Streamline gives every DLSSG evaluation a small buffer, DLSSG.OutputDisableInterpolation, where the
// generator answers whether that generated frame has to be thrown away: 0 shows it, anything else drops it. A
// replacement that never writes it leaves whatever was in it, and then Streamline can drop every frame it generated:
// they are paid for and none reaches the screen.
//
// For a replacement whose manifest asks for it ([Compat] WriteDisableInterpolation = 1) ILION writes the answer after
// its evaluation: 0 when it generated the frame, 1 when it failed (nothing broken is shown and the game goes on).
namespace DlssgOutputGate_Dx12
{
// A frame was dropped in this session: that answer stays in Streamline's buffer, and the provider picked next may not
// write its own either
inline std::atomic<bool> dropped { false };

// Whether the answer was written: false when Streamline gave no buffer or the list is too old to write it
inline bool Write(ID3D12GraphicsCommandList* cmdList, NVSDK_NGX_Parameter* parameters, bool showFrame)
{
    ID3D12Resource* buffer = nullptr;

    if (cmdList == nullptr || parameters == nullptr ||
        parameters->Get("DLSSG.OutputDisableInterpolation", &buffer) != NVSDK_NGX_Result_Success || buffer == nullptr)
        return false;

    const auto desc = buffer->GetDesc();

    if (desc.Dimension != D3D12_RESOURCE_DIMENSION_BUFFER || desc.Width < sizeof(UINT32))
        return false;

    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList2> list2;

    if (FAILED(cmdList->QueryInterface(IID_PPV_ARGS(&list2))))
        return false;

    // Streamline hands it over as a copy destination (checked with D3D12's debug layer), the state this write needs
    const D3D12_WRITEBUFFERIMMEDIATE_PARAMETER write { buffer->GetGPUVirtualAddress(), showFrame ? 0u : 1u };
    list2->WriteBufferImmediate(1, &write, nullptr);

    if (!showFrame)
        dropped.store(true);

    return true;
}

// ILION 1.5.6: Streamline shows DLSSG.OutputReal as the rendered frame whenever it hands one over, so the generator has
// to fill it even though it only repeats DLSSG.Backbuffer. A replacement that ignores it leaves an old image there: the
// screen goes one frame forward and one back, which looks like heavy ghosting as soon as the camera moves.
//
// For a replacement whose manifest asks for it ([Compat] WriteOutputReal = 1) ILION copies the rendered frame there, as
// the replacements that follow the interface do. True when there is nothing to fill.
inline bool WriteReal(ID3D12GraphicsCommandList* cmdList, NVSDK_NGX_Parameter* parameters)
{
    ID3D12Resource* target = nullptr;
    ID3D12Resource* source = nullptr;

    if (cmdList == nullptr || parameters == nullptr)
        return false;

    if (parameters->Get("DLSSG.OutputReal", &target) != NVSDK_NGX_Result_Success || target == nullptr)
        return true;

    if (parameters->Get("DLSSG.Backbuffer", &source) != NVSDK_NGX_Result_Success || source == nullptr)
        return false;

    if (source == target)
        return true;

    const auto from = source->GetDesc();
    const auto to = target->GetDesc();

    if (from.Width != to.Width || from.Height != to.Height || from.MipLevels != to.MipLevels ||
        from.DepthOrArraySize != to.DepthOrArraySize || !Reproject_Dx12::CopyCompatible(from.Format, to.Format))
        return false;

    // The states Streamline hands them over in, and gets them back in
    D3D12_RESOURCE_BARRIER barriers[2] {};
    barriers[0].Transition = { source, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                               D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE };
    barriers[1].Transition = { target, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                               D3D12_RESOURCE_STATE_COPY_DEST };
    cmdList->ResourceBarrier(2, barriers);
    cmdList->CopyResource(target, source);

    for (auto& barrier : barriers)
        std::swap(barrier.Transition.StateBefore, barrier.Transition.StateAfter);

    cmdList->ResourceBarrier(2, barriers);
    return true;
}
} // namespace DlssgOutputGate_Dx12
