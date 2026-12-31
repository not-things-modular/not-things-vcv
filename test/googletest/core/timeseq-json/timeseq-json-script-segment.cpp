#include "timeseq-json-shared.hpp"

void expectNoValueDurations(ScriptDuration& duration) {
	EXPECT_FALSE(duration.samplesValue);
	EXPECT_FALSE(duration.beatsValue);
	EXPECT_FALSE(duration.millisValue);
	EXPECT_FALSE(duration.samplesValue);
	EXPECT_FALSE(duration.hzValue);
}

void expectNoNonValueDurations(ScriptDuration& duration) {
	EXPECT_FALSE(duration.samples);
	EXPECT_FALSE(duration.bars);
	EXPECT_FALSE(duration.beats);
	EXPECT_FALSE(duration.hz);
	EXPECT_FALSE(duration.millis);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptWithNoSegmentsShouldSucceed) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	EXPECT_EQ(script->segments.size(), 0u);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptWithEmptySegmentsShouldSucceed) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = { { "segments", json::array() } };

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	EXPECT_EQ(script->segments.size(), 0u);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptWithNonArrayEmptySegmentsShouldFail) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = { { "segments", "not-an-array" } };

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Script_SegmentsArray, "/component-pool");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptSegmentsChildrenCanNotBeRefsAndMustHaveIf) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "ref", "segment-ref" } },
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_GT(validationErrors.size(), 0u);
	expectError(validationErrors, ValidationErrorCode::Id_String, "/component-pool/segments/0");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptRefSegmentsCanNotHaveOtherProperties) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	// A ref segment is not possible under the root segments array, so test this inside a segment-block instead.
	json["component-pool"] = {
		{ "segment-blocks", json::array({
			{ { "id", "segment-block-1" }, { "segments", json::array( {
				{ { "ref", "segment-1" }, { "duration", "some-duration" } },
				{ { "ref", "segment-1" }, { "actions", "some-actions" } },
				{ { "ref", "segment-1" }, { "segment-block", "some-segment-block" } },
				{ { "ref", "segment-1" }, { "disable-ui", "some-disable-ui" } }
			} ) } },
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 4u);
	expectError(validationErrors, ValidationErrorCode::Segment_RefOrInstance, "/component-pool/segment-blocks/0/segments/0");
	expectError(validationErrors, ValidationErrorCode::Segment_RefOrInstance, "/component-pool/segment-blocks/0/segments/1");
	expectError(validationErrors, ValidationErrorCode::Segment_RefOrInstance, "/component-pool/segment-blocks/0/segments/2");
	expectError(validationErrors, ValidationErrorCode::Segment_RefOrInstance, "/component-pool/segment-blocks/0/segments/3");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptIdShouldNotBeAllowedOutsideOfRootSegments) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segment-blocks", json::array({
			{ { "id", "segment-block-1" }, { "segments", json::array( {
				{ { "id", "segment-1" }, { "duration", { { "millis", 1 } } } }
			} ) } },
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Id_NotAllowed, "/component-pool/segment-blocks/0/segments/0");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptWithNonObjectSegmentShouldFail) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "millis", 1 } } } },
			"not-an-object",
			{ { "id", "segment-3" }, { "duration", { { "millis", 1 } } } },
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Script_SegmentObject, "/component-pool/segments/1");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseSegments) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "millis", 1 } } } },
			{ { "id", "segment-2" }, { "duration", { { "millis", 1 } } } },
			{ { "id", "segment-3" }, { "duration", { { "millis", 1 } } } },
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 3u);
	EXPECT_EQ(script->segments[0].id, "segment-1");
	EXPECT_EQ(script->segments[1].id, "segment-2");
	EXPECT_EQ(script->segments[2].id, "segment-3");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithoutSegmentId) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "duration", { { "millis", 1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Id_String, "/component-pool/segments/0");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailSegmentDuration) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "actions", json::array() } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Segment_DurationObject, "/component-pool/segments/0");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithNonObjectSegmentDuration) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", "not-an-object" } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Segment_DurationObject, "/component-pool/segments/0");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithNoChildren) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", json::object() } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_NoSamplesOrMillisOrBeatsOrHzOrTrigger, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithSamplesAndMillis) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 1 }, { "millis", 1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_EitherSamplesOrMillisOrBeatsOrHzOrTrigger, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithSamplesAndBeats) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 1 }, { "beats", 1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_EitherSamplesOrMillisOrBeatsOrHzOrTrigger, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithSamplesAndHz) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 1 }, { "hz", 100 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_EitherSamplesOrMillisOrBeatsOrHzOrTrigger, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithMillisAndBeat) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "millis", 1 }, { "beats", 1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_EitherSamplesOrMillisOrBeatsOrHzOrTrigger, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithMillisAndHz) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "millis", 1 }, { "hz", 100 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_EitherSamplesOrMillisOrBeatsOrHzOrTrigger, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithBeatsAndHz) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "beats", 1 }, { "hz", 100 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_EitherSamplesOrMillisOrBeatsOrHzOrTrigger, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithBarsButNoBeats) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "millis", 1 }, { "bars", 1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_BarsRequiresBeats, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithBarsButBeatsValue) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "bars", 1 }, { "beats", { { "variable", "the-beats-variable" } } } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_BarsRequiresBeats, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithNoBarsButZeroBeats) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "beats", 0 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_BeatsNotZero, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithNonNumberSamples) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", "1" } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_SamplesNumberOrValue, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithNegativeSamples) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", -1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_SamplesNumberOrValue, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithZeroSamples) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 0 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_SamplesNumberOrValue, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithFloatSamples) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 1.1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_SamplesNumberOrValue, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithNonNumberMillis) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "millis", "1" } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_MillisNumberOrValue, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithNegativeMillis) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "millis", -1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_MillisNumberOrValue, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithZeroMillis) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "millis", 0 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_MillisNumberOrValue, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithNonNumberBars) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", {  { "beats", 1 }, { "bars", "1" } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_BarsNumber, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithNegativeBars) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "beats", 1 }, { "bars", -1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_BarsNumber, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithZeroBars) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "beats", 1 }, { "bars", 0 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_BarsNumber, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithFloatBars) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "beats", 1 }, { "bars", 1.1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_BarsNumber, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithNonNumberBeats) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "beats", "1" } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_BeatsNumberOrValue, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithNegativeBeats) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "beats", -1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_BeatsNumberOrValue, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithZeroBeatsAndNoBars) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "beats", 0 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_BeatsNotZero, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithNonNumberHz) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "hz", "1" } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_HzNumberOrValue, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithNegativeHz) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "hz", -1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_HzNumberOrValue, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDurationWithZeroHz) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "hz", 0 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_HzNumberOrValue, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseDurationWithPositiveSamples) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 6942 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	ASSERT_TRUE(script->segments[0].duration.samples);
	EXPECT_EQ(*script->segments[0].duration.samples.get(), 6942u);
	EXPECT_FALSE(script->segments[0].duration.bars);
	EXPECT_FALSE(script->segments[0].duration.beats);
	EXPECT_FALSE(script->segments[0].duration.hz);
	EXPECT_FALSE(script->segments[0].duration.millis);
	expectNoValueDurations(script->segments[0].duration);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseDurationWithIntegerMillis) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "millis", 4269 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	ASSERT_TRUE(script->segments[0].duration.millis);
	EXPECT_EQ(*script->segments[0].duration.millis.get(), 4269);
	EXPECT_FALSE(script->segments[0].duration.bars);
	EXPECT_FALSE(script->segments[0].duration.beats);
	EXPECT_FALSE(script->segments[0].duration.hz);
	EXPECT_FALSE(script->segments[0].duration.samples);
	expectNoValueDurations(script->segments[0].duration);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseDurationWithFloatMillis) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "millis", 42.69f } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	ASSERT_TRUE(script->segments[0].duration.millis);
	EXPECT_EQ(*script->segments[0].duration.millis.get(), 42.69f);
	EXPECT_FALSE(script->segments[0].duration.bars);
	EXPECT_FALSE(script->segments[0].duration.beats);
	EXPECT_FALSE(script->segments[0].duration.hz);
	EXPECT_FALSE(script->segments[0].duration.samples);
	expectNoValueDurations(script->segments[0].duration);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseBarsWithNonZeroBeats) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "bars", 4 }, { "beats", 2 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	ASSERT_TRUE(script->segments[0].duration.bars);
	ASSERT_TRUE(script->segments[0].duration.beats);
	EXPECT_EQ(*script->segments[0].duration.bars.get(), 4u);
	EXPECT_EQ(*script->segments[0].duration.beats.get(), 2u);
	EXPECT_FALSE(script->segments[0].duration.millis);
	EXPECT_FALSE(script->segments[0].duration.hz);
	EXPECT_FALSE(script->segments[0].duration.samples);
	expectNoValueDurations(script->segments[0].duration);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseBarsWithZeroBeats) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "bars", 4 }, { "beats", 0 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	ASSERT_TRUE(script->segments[0].duration.bars);
	ASSERT_TRUE(script->segments[0].duration.beats);
	EXPECT_EQ(*script->segments[0].duration.bars.get(), 4u);
	EXPECT_EQ(*script->segments[0].duration.beats.get(), 0u);
	EXPECT_FALSE(script->segments[0].duration.millis);
	EXPECT_FALSE(script->segments[0].duration.hz);
	EXPECT_FALSE(script->segments[0].duration.samples);
	expectNoValueDurations(script->segments[0].duration);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseFloatBeats) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "beats", 2.5f } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	ASSERT_TRUE(script->segments[0].duration.beats);
	EXPECT_EQ(*script->segments[0].duration.beats.get(), 2.5f);
	EXPECT_FALSE(script->segments[0].duration.bars);
	EXPECT_FALSE(script->segments[0].duration.millis);
	EXPECT_FALSE(script->segments[0].duration.hz);
	EXPECT_FALSE(script->segments[0].duration.samples);
	expectNoValueDurations(script->segments[0].duration);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseIntegerHz) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "hz", 420 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	ASSERT_TRUE(script->segments[0].duration.hz);
	EXPECT_EQ(*script->segments[0].duration.hz.get(), 420);
	EXPECT_FALSE(script->segments[0].duration.bars);
	EXPECT_FALSE(script->segments[0].duration.millis);
	EXPECT_FALSE(script->segments[0].duration.beats);
	EXPECT_FALSE(script->segments[0].duration.samples);
	expectNoValueDurations(script->segments[0].duration);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseFloatHz) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "hz", 4.2f } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	ASSERT_TRUE(script->segments[0].duration.hz);
	EXPECT_EQ(*script->segments[0].duration.hz.get(), 4.2f);
	EXPECT_FALSE(script->segments[0].duration.bars);
	EXPECT_FALSE(script->segments[0].duration.millis);
	EXPECT_FALSE(script->segments[0].duration.beats);
	EXPECT_FALSE(script->segments[0].duration.samples);
	expectNoValueDurations(script->segments[0].duration);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseValueSamples) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", { { "ref", "value-ref" } } } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	ASSERT_TRUE(script->segments[0].duration.samplesValue);
	EXPECT_EQ(script->segments[0].duration.samplesValue->ref, "value-ref");
	EXPECT_FALSE(script->segments[0].duration.millisValue);
	EXPECT_FALSE(script->segments[0].duration.beatsValue);
	EXPECT_FALSE(script->segments[0].duration.hzValue);
	expectNoNonValueDurations(script->segments[0].duration);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnInvalidValueSamples) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", { { "voltage", "1" } } } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Value_VoltageFloat, "/component-pool/segments/0/duration/samples");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseValueMillis) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "millis", { { "ref", "value-ref" } } } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	ASSERT_TRUE(script->segments[0].duration.millisValue);
	EXPECT_EQ(script->segments[0].duration.millisValue->ref, "value-ref");
	EXPECT_FALSE(script->segments[0].duration.samplesValue);
	EXPECT_FALSE(script->segments[0].duration.beatsValue);
	EXPECT_FALSE(script->segments[0].duration.hzValue);
	expectNoNonValueDurations(script->segments[0].duration);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnInvalidValueMillis) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "millis", { { "voltage", "1" } } } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Value_VoltageFloat, "/component-pool/segments/0/duration/millis");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseValueBeats) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "beats", { { "ref", "value-ref" } } } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	ASSERT_TRUE(script->segments[0].duration.beatsValue);
	EXPECT_EQ(script->segments[0].duration.beatsValue->ref, "value-ref");
	EXPECT_FALSE(script->segments[0].duration.millisValue);
	EXPECT_FALSE(script->segments[0].duration.samplesValue);
	EXPECT_FALSE(script->segments[0].duration.hzValue);
	expectNoNonValueDurations(script->segments[0].duration);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnInvalidValueBeats) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "beats", { { "voltage", "1" } } } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Value_VoltageFloat, "/component-pool/segments/0/duration/beats");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseValueHz) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "hz", { { "ref", "value-ref" } } } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	ASSERT_TRUE(script->segments[0].duration.hzValue);
	EXPECT_EQ(script->segments[0].duration.hzValue->ref, "value-ref");
	EXPECT_FALSE(script->segments[0].duration.millisValue);
	EXPECT_FALSE(script->segments[0].duration.beatsValue);
	EXPECT_FALSE(script->segments[0].duration.samplesValue);
	expectNoNonValueDurations(script->segments[0].duration);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnInvalidValueHz) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "hz", { { "voltage", "1" } } } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Value_VoltageFloat, "/component-pool/segments/0/duration/hz");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldNotAllowBarsValue) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "beats", 1 }, { "bars", { { "ref", "value-ref" } } } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_BarsNumber, "/component-pool/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnDurationWithTriggerPreVersion140) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_3_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "trigger": "my-trigger" } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Feature_Not_In_Version, "/timelines/0/lanes/0/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnDurationWithNonStringTrigger) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "trigger": 1 } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_TriggerNotString, "/timelines/0/lanes/0/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnDurationWithEmptyStringTrigger) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "trigger": "" } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_TriggerNotString, "/timelines/0/lanes/0/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnDurationWithNonNumericDivision) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "trigger": "my-trigger", "division": "not-a-number" } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_DivisionNumberOrValue, "/timelines/0/lanes/0/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnDurationWithNonIntegerDivision) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "trigger": "my-trigger", "division": 2.1 } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_DivisionNumberOrValue, "/timelines/0/lanes/0/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnDurationWithZeroDivision) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "trigger": "my-trigger", "division": 0 } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_DivisionNumberOrValue, "/timelines/0/lanes/0/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnDurationWithNegativeDivision) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "trigger": "my-trigger", "division": -1 } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_DivisionNumberOrValue, "/timelines/0/lanes/0/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnDurationWithDivisionWithoutTrigger) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "millis": 5, "division": 2 } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_DivisionWithoutTrigger, "/timelines/0/lanes/0/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnDurationWithTriggerAndOtherTimeIndication) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "millis": 5, "trigger": "my-trigger" } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_EitherSamplesOrMillisOrBeatsOrHzOrTrigger, "/timelines/0/lanes/0/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseTriggerDurationWithoutDivision) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "trigger": "my-trigger" } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	EXPECT_EQ(script->timelines[0].lanes[0].segments[0].duration.triggerId, "my-trigger");
	EXPECT_FALSE(script->timelines[0].lanes[0].segments[0].duration.triggerDivision);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseTriggerDurationWithDivision) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "trigger": "my-trigger", "division": 5 } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	EXPECT_EQ(script->timelines[0].lanes[0].segments[0].duration.triggerId, "my-trigger");
	EXPECT_EQ(*script->timelines[0].lanes[0].segments[0].duration.triggerDivision, 5u);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnDurationWithTriggerWithANonNumericOrValueDivision) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "millis": 5, "division": "not-a-value-or-integer" } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_DivisionNumberOrValue, "/timelines/0/lanes/0/segments/0/duration/division");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnDurationWithTriggerWithAnInvalidValueDuration) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "trigger": "my-trigger", "division": { "not": "a value" } } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_GT(validationErrors.size(), 0u);
	expectError(validationErrors, ValidationErrorCode::Unknown_Property, "/timelines/0/lanes/0/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnDurationWithTriggerWithVoltageValueDivisionThatEvaluatesBelow1) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "trigger": "my-trigger", "division": { "voltage": 0.45 } } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Duration_DivisionNumberOrValue, "/timelines/0/lanes/0/segments/0/duration");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseTriggerDurationWithDivisionVoltageValueThatEvaluatesToOneOrHigher) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "trigger": "my-trigger", "division": { "voltage": 0.5 } } },
						{ "duration": { "trigger": "my-trigger", "division": { "voltage": 1 } } },
						{ "duration": { "trigger": "my-trigger", "division": { "voltage": 10 } } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	EXPECT_EQ(script->timelines[0].lanes[0].segments[0].duration.triggerId, "my-trigger");
	EXPECT_TRUE(script->timelines[0].lanes[0].segments[0].duration.triggerDivisionValue);
	EXPECT_TRUE(script->timelines[0].lanes[0].segments[0].duration.triggerDivisionValue->voltage);
	EXPECT_EQ(*script->timelines[0].lanes[0].segments[0].duration.triggerDivisionValue->voltage.get(), 0.5);
	EXPECT_EQ(script->timelines[0].lanes[0].segments[1].duration.triggerId, "my-trigger");
	EXPECT_TRUE(script->timelines[0].lanes[0].segments[1].duration.triggerDivisionValue);
	EXPECT_TRUE(script->timelines[0].lanes[0].segments[1].duration.triggerDivisionValue->voltage);
	EXPECT_EQ(*script->timelines[0].lanes[0].segments[1].duration.triggerDivisionValue->voltage.get(), 1);
	EXPECT_EQ(script->timelines[0].lanes[0].segments[2].duration.triggerId, "my-trigger");
	EXPECT_TRUE(script->timelines[0].lanes[0].segments[2].duration.triggerDivisionValue);
	EXPECT_TRUE(script->timelines[0].lanes[0].segments[2].duration.triggerDivisionValue->voltage);
	EXPECT_EQ(*script->timelines[0].lanes[0].segments[2].duration.triggerDivisionValue->voltage.get(), 10);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseTriggerDurationWithDivisionInputValue) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
    json json = R"({
		"type": "not-things_timeseq_script",
		"version": ")" SCRIPT_VERSION_1_4_0 R"(",
		"timelines": [
			{ "lanes": [
				{
					"segments": [
						{ "duration": { "trigger": "my-trigger", "division": { "input": 3 } } }
					]
				}
			] }
		]
	})"_json;

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	EXPECT_EQ(script->timelines[0].lanes[0].segments[0].duration.triggerId, "my-trigger");
	EXPECT_TRUE(script->timelines[0].lanes[0].segments[0].duration.triggerDivisionValue);
	EXPECT_TRUE(script->timelines[0].lanes[0].segments[0].duration.triggerDivisionValue->input);
	EXPECT_EQ(script->timelines[0].lanes[0].segments[0].duration.triggerDivisionValue->input->index, 3);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldSucceedWithoutActions) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	EXPECT_EQ(script->segments[0].actions.size(), 0u);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithNonArrayActions) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 1 } } }, { "actions", "not-an-array" } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Segment_ActionsArray, "/component-pool/segments/0");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithMixOfActionsAndNonObjectActionEntries) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 1 } } }, { "actions", json::array({
				{ { "ref", "action-1" } },
				"not-an-action",
				{ { "ref", "action-2" } },
			}) } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Segment_ActionObject, "/component-pool/segments/0/actions/1");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseMultipleActions) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 1 } } }, { "actions", json::array({
				{ { "ref", "action-1" } },
				{ { "ref", "action-2" } },
				{ { "ref", "action-3" } },
			}) } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	ASSERT_EQ(script->segments[0].actions.size(), 3u);
	EXPECT_EQ(script->segments[0].actions[0].ref, "action-1");
	EXPECT_EQ(script->segments[0].actions[1].ref, "action-2");
	EXPECT_EQ(script->segments[0].actions[2].ref, "action-3");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnNonBooleanDisableUi) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 1 } } }, { "disable-ui", "not-a-boolean" } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Segment_DisableUiBoolean, "/component-pool/segments/0");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailWithDuplicateSegmentIds) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 1 } } } },
			{ { "id", "segment-2" }, { "duration", { { "samples", 1 } } } },
			{ { "id", "segment-1" }, { "duration", { { "samples", 1 } } } },
			{ { "id", "segment-3" }, { "duration", { { "samples", 1 } } } },
			{ { "id", "segment-2" }, { "duration", { { "samples", 1 } } } },
			{ { "id", "segment-1" }, { "duration", { { "samples", 1 } } } },
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 3u);
	expectError(validationErrors, ValidationErrorCode::Id_Duplicate, "/component-pool/segments/2");
	expectError(validationErrors, ValidationErrorCode::Id_Duplicate, "/component-pool/segments/4");
	expectError(validationErrors, ValidationErrorCode::Id_Duplicate, "/component-pool/segments/5");

	EXPECT_NE(validationErrors[0].message.find("'segment-1"), std::string::npos);
	EXPECT_NE(validationErrors[1].message.find("'segment-2'"), std::string::npos);
	EXPECT_NE(validationErrors[2].message.find("'segment-1'"), std::string::npos);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseWithoutDisableUi) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	EXPECT_FALSE(script->segments[0].disableUi);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseFalseDisableUi) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 1 } } }, { "disable-ui", false } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	EXPECT_FALSE(script->segments[0].disableUi);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseTrueDisableUi) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-1" }, { "duration", { { "samples", 1 } } }, { "disable-ui", true } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	EXPECT_TRUE(script->segments[0].disableUi);
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnSegmentBlockCombinedWithDuration) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-block-1" }, { "segment-block", "segment-block-ref" }, { "duration", { { "samples", 1 } } } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Segment_BlockOrSegment, "/component-pool/segments/0");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldAllowActionsWithSegmentBlock) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-block-1" }, { "segment-block", "segment-block-ref" }, { "actions", json::array({
				{ { "ref", "action-1" } },
				{ { "ref", "action-2" } }
			}) } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	expectNoErrors(validationErrors);

	ASSERT_EQ(script->segments.size(), 1u);
	EXPECT_EQ(script->segments[0].id, "segment-block-1");
	EXPECT_TRUE(script->segments[0].segmentBlock);
	EXPECT_EQ(script->segments[0].segmentBlock.get()->ref, "segment-block-ref");
	ASSERT_EQ(script->segments[0].actions.size(), 2u);
	EXPECT_EQ(script->segments[0].actions[0].ref, "action-1");
	EXPECT_EQ(script->segments[0].actions[1].ref, "action-2");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnSegmentBlockCombinedWithDisableUi) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-block-1" }, { "segment-block", "segment-block-ref" }, { "disable-ui", false } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Segment_BlockOrSegment, "/component-pool/segments/0");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnNonStringSegmentBlock) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-block-1" }, { "segment-block", json::object() } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Segment_SegmentBlockString, "/component-pool/segments/0");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldFailOnEmptySegmentBlock) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-block-1" }, { "segment-block", "" } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Segment_SegmentBlockLength, "/component-pool/segments/0");
}

TEST(TimeSeqJsonScriptSegment, ParseScriptShouldParseSegmentBlock) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{ { "id", "segment-block-1" }, { "segment-block", "segment-block-ref" } }
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	EXPECT_NO_ERRORS(validationErrors);
	ASSERT_EQ(script->segments.size(), 1u);
	EXPECT_EQ(script->segments[0].id, "segment-block-1");
	EXPECT_TRUE(script->segments[0].segmentBlock);
	EXPECT_EQ(script->segments[0].segmentBlock.get()->ref, "segment-block-ref");
}

TEST(TimeSeqJsonScriptSegment, ParseSegmentWithUnknownPropertyShouldFail) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{
				{ "id", "segment-block-1" },
				{ "segment-block", "segment-block-ref" },
				{ "unknown-prop", "value" }
			}
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Unknown_Property, "/component-pool/segments/0");
	EXPECT_NE(validationErrors[0].message.find("'unknown-prop'"), std::string::npos) << validationErrors[0].message;
}

TEST(TimeSeqJsonScriptSegment, ParseSegmentWithUnknownPropertiesShouldFail) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{
				{ "id", "segment-block-1" },
				{ "segment-block", "segment-block-ref" },
				{ "unknown-prop-1", "value" },
				{ "unknown-prop-2", { { "child", "object" } } }
			}
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Unknown_Property, "/component-pool/segments/0");
	EXPECT_NE(validationErrors[0].message.find("'unknown-prop-1'"), std::string::npos) << validationErrors[0].message;
	EXPECT_NE(validationErrors[0].message.find("'unknown-prop-2'"), std::string::npos) << validationErrors[0].message;
}

TEST(TimeSeqJsonScriptSegment, ParseSegmentShouldAllowUnknownPropertyWithXPrefix) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{
				{ "id", "segment-block-1" },
				{ "segment-block", "segment-block-ref" },
				{ "x-unknown-prop-1", "value" },
				{ "x-unknown-prop-2", { { "child", "object" } } }
			}
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	expectNoErrors(validationErrors);
}

TEST(TimeSeqJsonScriptSegment, ParseSegmentWithUnknownPropertyOnDurationShouldFail) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{
				{ "id", "segment-block-1" },
				{ "duration", {
					{ "samples", 1 },
					{ "unknown-prop", "value" }
				} }
			}
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Unknown_Property, "/component-pool/segments/0/duration");
	EXPECT_NE(validationErrors[0].message.find("'unknown-prop'"), std::string::npos) << validationErrors[0].message;
}

TEST(TimeSeqJsonScriptSegment, ParseSegmentWithUnknownPropertiesOnDurationShouldFail) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{
				{ "id", "segment-block-1" },
				{ "duration", {
					{ "samples", 1 },
					{ "unknown-prop-1", "value" },
					{ "unknown-prop-2", { { "child", "object" } } }
				} }
			}
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	ASSERT_EQ(validationErrors.size(), 1u);
	expectError(validationErrors, ValidationErrorCode::Unknown_Property, "/component-pool/segments/0/duration");
	EXPECT_NE(validationErrors[0].message.find("'unknown-prop-1'"), std::string::npos) << validationErrors[0].message;
	EXPECT_NE(validationErrors[0].message.find("'unknown-prop-2'"), std::string::npos) << validationErrors[0].message;
}

TEST(TimeSeqJsonScriptSegment, ParseSegmentShouldAllowUnknownPropertyWithXPrefixOnDuration) {
	vector<ValidationError> validationErrors;
	JsonLoader jsonLoader;
	json json = getMinimalJson();
	json["component-pool"] = {
		{ "segments", json::array({
			{
				{ "id", "segment-block-1" },
				{ "duration", {
					{ "samples", 1 },
					{ "x-unknown-prop-1", "value" },
					{ "x-unknown-prop-2", { { "child", "object" } } }
				} }
			}
		}) }
	};

	shared_ptr<Script> script = loadScript(jsonLoader, json, validationErrors);
	expectNoErrors(validationErrors);
}
