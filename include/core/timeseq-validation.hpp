#pragma once

#include <string>
#include <vector>

namespace timeseq {

enum ValidationErrorCode {
	Ref_String = 1,
	Ref_Length = 2,
	Ref_NotAllowed = 3,
	Ref_NotFound = 4,
	Ref_CircularFound = 5,
	Id_String = 6,
	Id_Length = 7,
	Id_NotAllowed = 8,
	Id_Duplicate = 9,
	Unknown_Property = 10,
	Feature_Not_In_Version = 11,

	Script_TypeMissing = 101,
	Script_TypeUnsupported = 102,
	Script_VersionMissing = 103,
	Script_VersionUnsupported = 104,
	Script_TimelinesMissing = 105, // No longer applies since 1.3.0
	Script_TimelinesArray = 105, // Since 1.3.0
	Script_TimelineObject = 106,
	Script_SegmentBlocksArray = 107,
	Script_SegmentBlockObject = 108,
	Script_SegmentsArray = 109,
	Script_SegmentObject = 110,
	Script_InputsArray = 111,
	Script_InputObject = 112,
	Script_OutputsArray = 113,
	Script_OutputObject = 114,
	Script_CalcsArray = 115,
	Script_CalcObject = 116,
	Script_ValuesArray = 117,
	Script_ValueObject = 118,
	Script_ActionsArray = 119,
	Script_ActionObject = 120,
	Script_IfsArray = 121,
	Script_IfObject = 122,
	Script_InputTriggersArray = 123,
	Script_InputTriggerObject = 124,
	Script_GlobalActionsArray = 125,
	Script_GlobalActionsObject = 126,
	Script_GlobalActionTiming = 127,
	Script_ComponentPoolObject = 128,
	Script_TuningsArray = 129, // Since 1.1.0
	Script_TuningObject = 130, // Since 1.1.0
	Script_SequencesArray = 131, // Since 1.2.0
	Script_SequenceObject = 132, // Since 1.2.0
	Script_ClocksArray = 133, // Since 1.3.0
	Script_ClockObject = 134, // Since 1.3.0
	Script_EitherTimelinesOrClocks = 135, // Since 1.3.0

	Timeline_TimeScaleObject = 200,
	Timeline_LanesMissing = 201,
	Timeline_LaneObject = 202,
	Timeline_LoopLockBoolean = 203,

	TimeScale_SampleRateNumber = 303,
	TimeScale_BpmNumber = 304,
	TimeScale_BpbNumber = 305,
	TimeScale_BpbRequiresBpm = 306,
	TimeScale_Empty = 307,

	Lane_AutoStartBoolean = 400,
	Lane_LoopBoolean = 401,
	Lane_RepeatNumber = 402,
	Lane_StartTriggerString = 403,
	Lane_StartTriggerLength = 404,
	Lane_RestartTriggerString = 405,
	Lane_RestartTriggerLength = 406,
	Lane_StopTriggerString = 407,
	Lane_StopTriggerLength = 408,
	Lane_SegmentsMissing = 409,
	Lane_SegmentObject = 410,
	Lane_DisableUiBoolean = 411,

	If_RefOrinstance = 500,
	If_EqArray = 501,
	If_NeArray = 502,
	If_LtArray = 503,
	If_LteArray = 504,
	If_GtArray = 505,
	If_GteArray = 506,
	If_AndArray = 507,
	If_OrArray = 508,
	If_NoOperation = 509,
	If_MultipleOperations = 510,
	If_TwoValues = 511,
	If_ValueObject = 512,
	If_ToleranceNumber = 513,

	Segment_RefOrInstance = 600,
	Segment_DurationObject = 601,
	Segment_ActionsArray = 602,
	Segment_ActionObject = 603,
	Segment_SegmentBlockString = 604,
	Segment_SegmentBlockLength = 605,
	Segment_SegmentBlockActionTimings = 606,
	Segment_BlockOrSegment = 607,
	Segment_DisableUiBoolean = 608,

	SegmentBlock_RefOrInstance = 700,
	SegmentBlock_SegmentsArray = 701,
	SegmentBlock_SegmentObject = 702,
	SegmentBlock_RepeatNumber = 703,

	Duration_SamplesNumberOrValue = 800,
	Duration_MillisNumberOrValue = 801,
	Duration_BarsNumber = 802,
	Duration_BeatsNumberOrValue = 803,
	Duration_HzNumberOrValue = 804,
	Duration_NoSamplesOrMillisOrBeatsOrHzOrTrigger = 805,
	Duration_EitherSamplesOrMillisOrBeatsOrHzOrTrigger = 806,
	Duration_BarsRequiresBeats = 807,
	Duration_BeatsButNoBmp = 808,
	Duration_BarsButNoBpb = 809,
	Duration_BeatsNotZero = 810,
	Duration_TriggerNotString = 811, // Since 1.4.0
	Duration_DivisionNumberOrValue = 812, // Since 1.4.0
	Duration_DivisionWithoutTrigger = 813, // Since 1.4.0

	Action_RefOrInstance = 900,
	Action_TimingEnum = 901,
	Action_SetValueObject = 902,
	Action_SetVariableObject = 903,
	Action_SetPolyphonyObject = 904,
	Action_SetLabelObject = 905,
	Action_AssertObject = 906,
	Action_TriggerString = 907,
	Action_TriggerLength = 908,
	Action_StartValueObject = 909,
	Action_EndValueObject = 910,
	Action_EaseFactorFloat = 911,
	Action_EaseFactorRange = 912,
	Action_EaseAlgorithmEnum = 913,
	Action_OutputObject = 914,
	Action_VariableString = 915,
	Action_VariableLength = 916,
	Action_IfObject = 917,
	Action_NonGlideProperties = 918,
	Action_MissingGlideValues = 919,
	Action_MissingGlideActions = 920,
	Action_TooManyGlideActions = 921,
	Action_GlidePropertiesOnNonGlideAction = 922,
	Action_MissingNonGlideProperties = 923,
	Action_TooManyNonGlideProperties = 924,
	Action_NonGateProperties = 925,
	Action_GateHighRatioFloat = 926,
	Action_GateHighRatioRange = 927,
	Action_GateOutput = 928,
	Action_MoveSequenceObject = 929, // Since 1.2.0
	Action_ClearSequenceString = 930, // Since 1.2.0
	Action_ClearSequenceLength = 931, // Since 1.2.0
	Action_AddToSequenceObject = 932, // Since 1.2.0
	Action_RemoveFromSequenceObject = 933, // Since 1.2.0
	Action_GateHighDurationObject = 934, // Since 1.3.0
	Action_GateHighRatioOrGateHighDuration = 935, // Since 1.3.0
	Action_GateHighDurationTrigger = 936, // Since 1.4.0
	Action_GateActionWithTriggerDurationWithoutDivision = 937, // Since 1.4.0

	SetValue_OutputObject = 1000,
	SetValue_ValueObject = 1001,

	SetVariable_NameString = 1100,
	SetVariable_NameLength = 1101,
	SetVariable_ValueObject = 1102,

	SetPolyphony_IndexNumber = 1200,
	SetPolyphony_IndexRange = 1201,
	SetPolyphony_ChannelsNumber = 1202,
	SetPolyphony_ChannelsRange = 1203,

	Assert_NameString = 1301,
	Assert_NameLength = 1302,
	Assert_ExpectObject = 1303,
	Assert_StopOnFailBool = 1304,

	Value_RefOrInstance = 1400,
	Value_NoActualValue = 1402,
	Value_MultipleValues = 1403,
	Value_VoltageFloat = 1404,
	Value_VoltageRange = 1405,
	Value_VariableString = 1406,
	Value_VariableNonEmpty = 1407,
	Value_NoteString = 1408,
	Value_NoteFormat = 1409,
	Value_InputObject = 1410,
	Value_OutputObject = 1411,
	Value_RandObject = 1412,
	Value_CalcArray = 1413,
	Value_CalcObject = 1414,
	Value_QuantizeBool = 1415,
	Value_NoLimitBoolean = 1416,
	Value_NoLimitOnNonVoltage = 1417,

	Output_RefOrInstance = 1500,
	Output_IndexNumber = 1501,
	Output_IndexRange = 1502,
	Output_ChannelNumber = 1503,
	Output_ChannelRange = 1504,

	Input_RefOrInstance = 1600,
	Input_IndexNumber = 1601,
	Input_IndexRange = 1602,
	Input_ChannelNumber = 1603,
	Input_ChannelRange = 1604,

	Rand_LowerObject = 1700,
	Rand_UpperObject = 1701,

	Calc_RefOrInstance = 1800,
	Calc_NoOperation = 1801,
	Calc_MultipleOperations = 1802,
	Calc_AddObject = 1803,
	Calc_SubObject = 1804,
	Calc_DivObject = 1805,
	Calc_MultObject = 1806,
	Calc_MaxObject = 1807, // Since 1.1.0
	Calc_MinObject = 1808, // Since 1.1.0
	Calc_RemainObject = 1809, // Since 1.1.0
	Calc_TruncBoolean = 1810, // Since 1.1.0
	Calc_FracBoolean = 1811, // Since 1.1.0
	Calc_RoundString = 1812, // Since 1.1.0
	Calc_RoundEnum = 1813, // Since 1.1.0
	Calc_QuantizeObject = 1814, // Since 1.1.0
	Calc_QuantizeTuningNotFound = 1815, // Since 1.1.0
	Calc_SignString = 1816, // Since 1.1.0
	Calc_SignEnum = 1817, // Since 1.1.0
	Calc_VtofBoolean = 1818, // Since 1.1.0

	InputTrigger_IdString = 1900,
	InputTrigger_IdLength = 1901,
	InputTrigger_InputObject = 1902,

	SetLabel_IndexNumber = 2000,
	SetLabel_IndexRange = 2001,
	SetLabel_LabelString = 2002,
	SetLabel_LabelLength = 2003,

	Tuning_RefOrInstance = 2100, // Since 1.1.0
	Tuning_NotesArray = 2101, // Since 1.1.0
	Tuning_NotesArraySize = 2102, // Since 1.1.0
	Tuning_NoteFloatOrString = 2103, // Since 1.1.0
	Tuning_NoteFormat = 2104, // Since 1.1.0

	Sequence_RefOrInstance = 2200, // Since 1.2.0
	Sequence_SharedBoolean = 2201, // Since 1.2.0
	Sequence_RetrieveVoltageOnceBoolean = 2202, // Since 1.2.0
	Sequence_ValuesArray = 2203, // Since 1.2.0
	Sequence_ValueObject = 2204, // Since 1.2.0

	SequenceValue_EmptyString = 2301, // Since 1.2.0
	SequenceValue_IdString = 2302, // Since 1.2.0
	SequenceValue_IdLength = 2303, // Since 1.2.0
	SequenceValue_MoveDirectionString = 2304, // Since 1.2.0
	SequenceValue_MoveDirectionEnum = 2305, // Since 1.2.0
	SequenceValue_WrapBoolean = 2306, // Since 1.2.0
	SequenceValue_StringOrObject = 2307, // Since 1.2.0
	SequenceValue_SequenceNotFound = 2308, // Since 1.2.0

	MoveSequence_IdString = 2400, // Since 1.2.0
	MoveSequence_IdLength = 2401, // Since 1.2.0
	MoveSequence_PositionNumber = 2402, // Since 1.2.0
	MoveSequence_WrapBoolean = 2403, // Since 1.2.0
	MoveSequence_MoveDirectionString = 2404, // Since 1.2.0
	MoveSequence_MoveDirectionEnum = 2405, // Since 1.2.0
	MoveSequence_NoWrapWithPosition = 2406, // Since 1.2.0
	MoveSequence_SequenceNotFound = 2407, // Since 1.2.0
	MoveSequence_EitherDirectionOrPosition = 2408, // Since 1.2.0
	MoveSequence_NonSharedSequence = 2409, // Since 1.2.0

	AddToSequence_IdString = 2500, // Since 1.2.0
	AddToSequence_IdLength = 2501, // Since 1.2.0
	AddToSequence_ValueObject = 2502, // Since 1.2.0
	AddToSequence_PositionNumber = 2503, // Since 1.2.0
	AddToSequence_AsConstantVoltageBoolean = 2504, // Since 1.2.0
	AddToSequence_SequenceNotFound = 2505, // Since 1.2.0

	RemoveFromSequence_IdString = 2600, // Since 1.2.0
	RemoveFromSequence_IdLength = 2601, // Since 1.2.0
	RemoveFromSequence_PositionNumber = 2602, // Since 1.2.0
	RemoveFromSequence_SequenceNotFound = 2603, // Since 1.2.0

	ClearSequence_SequenceNotFound = 2700, // Since 1.2.0

	Clock_TimeScaleObject = 2800, // Since 1.3.0
	Clock_LanesMissing = 2801, // Since 1.3.0
	Clock_LaneObject = 2802, // Since 1.3.0

	ClockLane_AutoStartBoolean = 2900,
	ClockLane_DurationsMissing = 2901, // Since 1.3.0
	ClockLane_DurationObject = 2902, // Since 1.3.0
	ClockLane_OutputObject = 2903, // Since 1.3.0
	ClockLane_StartTriggerString = 2904, // Since 1.3.0
	ClockLane_StartTriggerLength = 2905, // Since 1.3.0
	ClockLane_RestartTriggerString = 2906, // Since 1.3.0
	ClockLane_RestartTriggerLength = 2907, // Since 1.3.0
	ClockLane_StopTriggerString = 2908, // Since 1.3.0
	ClockLane_StopTriggerLength = 2909, // Since 1.3.0
	ClockLane_DisableUiBoolean = 2910, // Since 1.3.0
	ClockLane_GateHighRatioFloat = 2911, // Since 1.3.0
	ClockLane_GateHighRatioRange = 2912, // Since 1.3.0
	ClockLane_GateHighDurationObject = 2913, // Since 1.3.0
	ClockLane_GateHighRatioOrGateHighDuration = 2914, // Since 1.3.0
	ClockLane_GateHighDurationTrigger = 2915, // Since 1.4.0

	NoError = 0,
};


struct ValidationError {
	ValidationError(const std::string& location, const std::string& message) : location(location), message(message) {}
	ValidationError(const ValidationError& validationError) : location(validationError.location), message(validationError.message) {}

	std::string location;
	std::string message;

	bool operator ==(const ValidationError& error) const {
		return (error.location == location) && (error.message == message);
	}
};

const std::string createValidationErrorMessage(ValidationErrorCode code, ...);
const std::string createValidationErrorLocation(const std::vector<std::string>& location);

template <typename... Args>
void addValidationError(std::vector<ValidationError>* validationErrors, const std::vector<std::string>& location, ValidationErrorCode code, Args&&... args)
{
    if (!validationErrors)
        return;

    validationErrors->emplace_back(createValidationErrorLocation(location), createValidationErrorMessage(code, std::forward<Args>(args)..., ""));
};

}