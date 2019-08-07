/* -*-  Mode: C++; c-file-style: "gnu"; indent-tabs-mode:nil; -*- */
/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation;
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Authors: Sébastien Deronne <sebastien.deronne@gmail.com>
 */

// This example is to show difference among NIST, YANS and MatlabOdfm error rate models for HT rates.
//
// It outputs plots of the Frame Error Rate versus the Signal-to-noise ratio for
// NIST, YANS and MatlabOfdm error rate models and for HT MCS 0, 4 and 7 value.

#include "ns3/core-module.h"
#include "ns3/yans-error-rate-model.h"
#include "ns3/nist-error-rate-model.h"
#include "ns3/matlab-ofdm-error-rate-model.h"
#include "ns3/gnuplot.h"

#include <fstream>
#include <vector>
#include <cmath>

using namespace ns3;

int main (int argc, char *argv[])
{
  uint32_t FrameSize = 1500; //bytes
  bool matlab_em = 1;
  bool yans_em = 1;
  bool nist_em = 1;
  std::ofstream errormodelfile ("wifi-frame-error-rate-models-11n.plt");

  std::vector <std::string> modes;

  modes.push_back ("HtMcs0");
  modes.push_back ("HtMcs4");
  modes.push_back ("HtMcs7");

  CommandLine cmd;
  cmd.AddValue ("FrameSize", "The frame size", FrameSize);
  cmd.AddValue ("include-matlab-em", "set 0 to exclude matlab error model, default:true", matlab_em);
  cmd.AddValue ("include-yans-em", "set 0 to exclude matlab error model, default:true", yans_em);
  cmd.AddValue ("include-nist-em", "set 0 to exclude matlab error model, default:true", nist_em);
  cmd.Parse (argc, argv);

  Gnuplot errormodelsplot = Gnuplot ("wifi-frame-error-rate-models-11n.eps");

  Ptr <YansErrorRateModel> yans = CreateObject<YansErrorRateModel> ();
  Ptr <NistErrorRateModel> nist = CreateObject<NistErrorRateModel> ();
  Ptr <MatlabOfdmErrorRateModel> matlabofdm = CreateObject<MatlabOfdmErrorRateModel> ();
  matlabofdm->DoInitialize ();
  WifiTxVector txVector;
  std::stringstream ss;
  for (uint32_t i = 0; i < modes.size (); i++)
    {
      std::cout << modes[i] << std::endl;
      Gnuplot2dDataset yansdataset (modes[i]);
      Gnuplot2dDataset nistdataset (modes[i]);
      Gnuplot2dDataset matlabofdmdataset (modes[i]);
      txVector.SetMode (modes[i]);

      for (double snr = -5.0; snr <= 30.0; snr += 0.1)
        {
          double ps = yans->GetChunkSuccessRate (WifiMode (modes[i]), txVector, std::pow (10.0,snr / 10.0), FrameSize * 8);
          if (ps < 0 || ps > 1)
            {
              //error
              return 0;
            }
          yansdataset.Add (snr, 1 - ps);
          ps = nist->GetChunkSuccessRate (WifiMode (modes[i]), txVector, std::pow (10.0,snr / 10.0), FrameSize * 8);
          if (ps < 0 || ps > 1)
            {
              //error
              return 0;
            }
          nistdataset.Add (snr, 1 - ps);
          ps = matlabofdm->GetFrameSuccessRate (WifiMode (modes[i]), txVector, std::pow (10.0,snr / 10.0), FrameSize);
          if (ps < 0 || ps > 1)
            {
              //error
              return 0;
            }
          matlabofdmdataset.Add (snr, 1 - ps);
        }

      ss.str ("");
      ss << "Yans-" << modes[i];
      yansdataset.SetTitle (ss.str ());
      ss.str ("");
      ss << "Nist-" << modes[i];
      nistdataset.SetTitle (ss.str ());
      ss.str ("");
      ss << "MatlabOfdm-" << modes[i];
      matlabofdmdataset.SetTitle (ss.str ());

      if (matlab_em == 1)
        {
          errormodelsplot.AddDataset (matlabofdmdataset);
        }
      if (yans_em == 1)
        {
          errormodelsplot.AddDataset (yansdataset);
        }
      if (nist_em == 1)
        {
          errormodelsplot.AddDataset (nistdataset);
        }

    }

  errormodelsplot.SetTerminal ("postscript eps color enh \"Times-BoldItalic\"");
  errormodelsplot.SetLegend ("SNR(dB)", "Frame Error Rate");

  if (matlab_em + yans_em + nist_em == 3)
    {
      errormodelsplot.SetExtra  ("set xrange [-5:30]\n\
set log y\n\
set yrange [0.0001:1]\n\
set style line 1 linewidth 5 linecolor rgb \"red\" \n\
set style line 2 linewidth 5 linecolor rgb \"green\"\n\
set style line 3 linewidth 5 linecolor rgb \"blue\"\n\
set style line 4 linewidth 5 linecolor rgb \"red\" \n\
set style line 5 linewidth 5 linecolor rgb \"green\"\n\
set style line 6 linewidth 5 linecolor rgb \"blue\"\n\
set style line 7 linewidth 5 linecolor rgb \"red\" \n\
set style line 8 linewidth 5 linecolor rgb \"green\"\n\
set style line 9 linewidth 5 linecolor rgb \"blue\"\n\
set style increment user"                                                                                                                                                                                                                                                                                                                                   );
    }
  else if (matlab_em + yans_em + nist_em == 2)
    {
      errormodelsplot.SetExtra  ("set xrange [-5:30]\n\
set log y\n\
set yrange [0.0001:1]\n\
set style line 1 linewidth 5 linecolor rgb \"red\" \n\
set style line 2 linewidth 5 linecolor rgb \"green\"\n\
set style line 3 linewidth 5 linecolor rgb \"red\" \n\
set style line 4 linewidth 5 linecolor rgb \"green\"\n\
set style line 5 linewidth 5 linecolor rgb \"red\" \n\
set style line 6 linewidth 5 linecolor rgb \"green\"\n\
set style increment user"                                                                                                                                                                                                                                                                                                                                   );
    }
  else
    {
      errormodelsplot.SetExtra  ("set xrange [-5:30]\n\
set log y\n\
set yrange [0.0001:1]\n\
set style line 1 linewidth 5 linecolor rgb \"red\" \n\
set style line 2 linewidth 5 linecolor rgb \"red\" \n\
set style line 3 linewidth 5 linecolor rgb \"red\" \n\
set style increment user"                                                                                                                                                                                                                                                                                                                                   );
    }
  errormodelsplot.GenerateOutput (errormodelfile);
  errormodelfile.close ();
}
