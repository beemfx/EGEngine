// (c) 2020 Beem Media. All rights reserved.

#include "EGMake_SteamVDF.h"
#include "EGWnd.h"
#include "EGPath2.h"
#include "EGFileData.h"
#include "EGToolsHelper.h"
#include "EGOsFile.h"

static eg_bool EGMake_SteamVDF_IsValidValue( const eg_d_string8& Value )
{
	// Values are written inside quotes, so they can't contain quotes themselves.
	for( eg_size_t i=0; i<Value.Len(); i++ )
	{
		if( (*Value)[i] == '"' )
		{
			return false;
		}
	}
	return true;
}

int EGMake_SteamVDF_main( int argc , char* argv[] )
{
	unused( argc , argv );

	EGLogf( eg_log_t::General , "Steam VDF" );

	EGWndAppParms AppParms;
	EGWnd_GetAppParmsFromCommandLine( AppParms );

	const eg_d_string16 OutputDir = *EGPath2_CleanPath( AppParms.GetParmValue( "-out" ).String() , L'/' );
	const eg_d_string8 AppId = AppParms.GetParmValue( "-appid" );
	const eg_d_string8 DepotId = AppParms.GetParmValue( "-depotid" );
	const eg_d_string8 Desc = AppParms.GetParmValue( "-desc" );
	const eg_d_string8 ContentRoot = AppParms.GetParmValue( "-contentroot" );
	const eg_d_string8 SetLive = AppParms.GetParmValue( "-setlive" );
	const eg_d_string8 BuildOutputParm = AppParms.GetParmValue( "-buildoutput" );
	const eg_d_string8 ExcludeParm = AppParms.GetParmValue( "-exclude" );
	const eg_bool bWantPreview = AppParms.ContainsType( "-preview" );

	const eg_d_string8 BuildOutput = BuildOutputParm.Len() > 0 ? BuildOutputParm : eg_d_string8( "output" );
	const eg_d_string8 Exclude = ExcludeParm.Len() > 0 ? ExcludeParm : eg_d_string8( "*.pdb" );

	if( OutputDir.Len() == 0 || AppId.Len() == 0 || DepotId.Len() == 0 || Desc.Len() == 0 || ContentRoot.Len() == 0 )
	{
		EGLogf( eg_log_t::General , "Usage: STEAMVDF -out <dir> -appid <id> -depotid <id> -desc <description> -contentroot <dir> [-setlive <branch>] [-preview] [-buildoutput <dir>] [-exclude <pattern>]" );
		EGLogf( eg_log_t::General , "contentroot and buildoutput are relative to the output directory unless absolute." );
		return -1;
	}

	const eg_d_string8* Values[] = { &AppId , &DepotId , &Desc , &ContentRoot , &SetLive , &BuildOutput , &Exclude };
	for( const eg_d_string8* Value : Values )
	{
		if( !EGMake_SteamVDF_IsValidValue( *Value ) )
		{
			EGLogf( eg_log_t::General , "VDF values cannot contain quotes: %s" , **Value );
			return -1;
		}
	}

	if( !EGOsFile_CreateDirectory( *OutputDir ) )
	{
		EGLogf( eg_log_t::General , "Failed to create output directory \"%s\"." , *eg_d_string8( *OutputDir ) );
		return -1;
	}

	const eg_d_string8 DepotFileName = eg_d_string8( "depot.vdf" );
	const eg_d_string8 AppFileName = eg_d_string8( "app.vdf" );

	eg_d_string8 DepotStr;
	DepotStr += "\"DepotBuildConfig\"\r\n{\r\n";
	DepotStr += eg_d_string8( "\t\"DepotID\" \"" ) + *DepotId + "\"\r\n";
	DepotStr += eg_d_string8( "\t\"contentroot\" \"" ) + *ContentRoot + "\"\r\n";
	DepotStr += "\t\"FileMapping\"\r\n\t{\r\n";
	DepotStr += "\t\t\"LocalPath\" \"*\"\r\n";
	DepotStr += "\t\t\"DepotPath\" \".\"\r\n";
	DepotStr += "\t\t\"recursive\" \"1\"\r\n";
	DepotStr += "\t}\r\n";
	DepotStr += eg_d_string8( "\t\"FileExclusion\" \"" ) + *Exclude + "\"\r\n";
	DepotStr += "}\r\n";

	eg_d_string8 AppStr;
	AppStr += "\"appbuild\"\r\n{\r\n";
	AppStr += eg_d_string8( "\t\"appid\" \"" ) + *AppId + "\"\r\n";
	AppStr += eg_d_string8( "\t\"desc\" \"" ) + *Desc + "\"\r\n";
	AppStr += eg_d_string8( "\t\"buildoutput\" \"" ) + *BuildOutput + "\"\r\n";
	AppStr += eg_d_string8( "\t\"contentroot\" \"" ) + *ContentRoot + "\"\r\n";
	if( SetLive.Len() > 0 )
	{
		AppStr += eg_d_string8( "\t\"setlive\" \"" ) + *SetLive + "\"\r\n";
	}
	AppStr += eg_d_string8( "\t\"preview\" \"" ) + (bWantPreview ? "1" : "0") + "\"\r\n";
	AppStr += "\t\"local\" \"\"\r\n";
	AppStr += "\t\"depots\"\r\n\t{\r\n";
	AppStr += eg_d_string8( "\t\t\"" ) + *DepotId + "\" \"" + *DepotFileName + "\"\r\n";
	AppStr += "\t}\r\n";
	AppStr += "}\r\n";

	auto SaveVdf = [&OutputDir]( const eg_d_string8& FileName , const eg_d_string8& Contents ) -> eg_bool
	{
		eg_d_string16 OutputFile = OutputDir;
		OutputFile.Append( L"/" );
		OutputFile.Append( *eg_d_string16( *FileName ) );
		EGLogf( eg_log_t::General , "Writing \"%s\"..." , *eg_d_string8( *OutputFile ) );
		EGFileData OutFileData( eg_file_data_init_t::HasOwnMemory );
		OutFileData.WriteStr8( *Contents );
		return EGToolsHelper_SaveFile( *OutputFile , OutFileData );
	};

	return ( SaveVdf( DepotFileName , DepotStr ) && SaveVdf( AppFileName , AppStr ) ) ? 0 : -1;
}
